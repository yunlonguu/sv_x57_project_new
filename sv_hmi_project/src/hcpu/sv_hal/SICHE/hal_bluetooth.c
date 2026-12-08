/**
 * @file hal_bluetooth.c
 * @brief 蓝牙硬件抽象层实现 (SICHE/SF32LB58X 平台)
 * @date 2026-07-07
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_os.h"
#include "hal_bluetooth.h"
#include "common_log.h"
#include "bts2_app_inc.h"
#include "bt_connection_manager.h"   /* bt_cm_get_bonded_dev / bt_cm_delete_bonded_devs* */
#include <string.h>
#include <stdio.h>
#include "bf0_sibles.h"
#include "bf0_ble_common.h"
#include "bf0_ble_gap.h"
#include "bts2_app_pbap_c.h"
/* BLE 上行数据通道: 广播 + 串行传输服务 (移植自 app_screen_casting.c) */
#include "bf0_sibles_advertising.h"
#include "bf0_sibles_serial_trans_service.h"

/* RT-Thread 蓝牙设备框架(bt_device): 蓝牙命令统一经 rt_device_control() 下发 */
#include <rtdevice.h>                /* rt_device_find() / rt_device_control() */
#include "bt_device.h"               /* rt_device_t / BT_CONTROL_* / bt_mac_t / phone_number_t 等 */

/* ======================================================================
 * BLE 上行数据通道 (由 HAL 接管: 串行传输服务初始化 + 广播 + 数据回调)
 *   通道: BLE 串行传输, 上层按句柄中的 cate_id 区分业务:
 *         当前仅 0x01 投屏命令通道 (SV_BT_BLE_CATE_DFU)
 *   流程: BLE上电事件(协议栈任务) → 只发信号量 → hal_bt_ble_poweron_thread:
 *         ble_serial_tran_init()(注册GATT服务) + 起广播(上层已调 ble_start 时)
 *         → 手机连接/写入 → hal_bluetooth_ble_serial_tran_callback() → 回调上交上层
 *   数据: 不缓冲, 收到即回调上交(数据指针仅在回调内有效, 上层需立即消费或拷贝)
 *
 *   !!! 上下文约束(踩过坑, 勿改) !!!
 *     sibles_register_svc_128()/sibles_advertising_* 内部是
 *     "sifli_msg_send() + sifli_sem_take() 等协议栈回执"的同步调用,
 *     而回调(sifli_sem_release)由 sifli_mbox_process() 处理 —— BLE_POWER_ON_IND
 *     又正是它同步派发出来的。故这些接口**严禁**在 BLE 事件回调里直调(会死锁),
 *     必须在线程上下文执行(见 hal_bt_ble_poweron_thread)。
 *
 *   !!! cate_id 注册互斥 (SV_BT_BLE_TAKEOVER_BY_HAL) !!!
 *     本层接管哪些通道, App 侧就必须关闭同名注册
 *     (App 侧三个示例模块的注册均已停用, 见 app_screen_casting/navi/ctrl.c 内注释);
 *     同一 cate_id 重复注册时 SDK 分发"命中即 break", 生效者取决于链接顺序。
 * ====================================================================== */
/** @brief 数据通道用连接间隔(单位1.25ms, 12*1.25=15ms 高速档; 与 App 原取值一致) */
#define HAL_BT_BLE_CONN_INTERVAL         12U
/** @brief 连接索引无效值 (与 SDK 约定一致) */
#define HAL_BT_BLE_CONN_IDX_INVALID      0xFFU
/** @brief 广播间隔(单位0.625ms, 0x30*0.625=30ms; 与 App 原取值一致) */
#define HAL_BT_BLE_ADV_INTERVAL          0x30U
/** @brief 广播设备名(手机端按此名称搜索连接; 与 App 原取值一致) */
#define HAL_BT_BLE_DEV_NAME              "SV_SCREEN_CAST"
/** @brief MTU 未协商(默认 23)时的下行单包安全上限(字节, 含 cate_id)
 *  @note 实机结论(2026-10-19): MTU=23 时 27B 的 70 上报帧会走 SDK 分片路径,
 *        随后在 rt_memheap_free 断言(堆头 magic 被写坏 → 死机);
 *        23B 及以下(与 CMD 44 应答同级)长期稳定。协商到 247 后不再限制 */
#define HAL_BT_BLE_SAFE_SINGLE_LEN       23U
/** @brief 允许发"最大帧"的 MTU 门限: 208
 *  @note 最大下行帧 = cate_id 1B + cmd 2B + len 2B + 负载 200B = 205B,
 *        串行传输层再加 [flag][len] 2B = 207B, ATT 头 3B → 需要 MTU ≥ 210;
 *        取 208 与上层 APP_BT_REPORT_MTU_MIN 对齐(双方都不许越线)。
 *        低于本值时只允许 HAL_BT_BLE_SAFE_SINGLE_LEN 以内的小帧 */
#define HAL_BT_BLE_MTU_MAX_FRAME_MIN     208U
/** @brief BLE上电后初始化线程栈大小(字节, 需容纳 sibles 同步调用与日志格式化) */
#define HAL_BT_BLE_PWR_THREAD_STACK_SIZE 4096U
/** @brief BLE上电后初始化线程优先级 */
#define HAL_BT_BLE_PWR_THREAD_PRIORITY   5U
/** @brief 下行发送成功日志的 hex 打印上限(字节, 超出部分仅以 "..." 提示, 防止刷屏) */
#define HAL_BT_SEND_LOG_DUMP_MAX         32U

/* ======================================================================
 * HFP 电话语音转发 (手机HF <-> 耳机AG)
 *   依赖 CFG_BT_VOICE_RELAY: 在 proj.conf 中通过 CONFIG_CFG_BT_VOICE_RELAY=y 开启。
 *   板子作为中间人: HF 侧连手机(板子模拟耳机), AG 侧连耳机(板子模拟手机),
 *   通过 hfp_audio_relay_option() 将手机 SCO 音频桥接到耳机 SCO。
 * ====================================================================== */
#include "hfp_audio_api.h"

#define HAL_HFP_RELAY_INVALID_CHANNEL    0xffff

/* ======================================================================
 * 蓝牙角色管理(Phone / Ear1 / Ear2)
 * ====================================================================== */
typedef enum {
    SV_BT_ROLE_PHONE = 0,  /* 手机   */
    SV_BT_ROLE_EAR1  = 1,  /* 耳机1  */
    SV_BT_ROLE_EAR2  = 2,  /* 耳机2  */
    SV_BT_ROLE_NUM
} sv_bt_role_t;

typedef struct {
    sv_uint8_t  in_use;     /* 0=空 1=已记录 */
    sv_uint8_t  addr[6];    /* 该角色对端 MAC */
} sv_bt_role_dev_t;

static sv_bt_role_dev_t s_bt_role_dev[SV_BT_ROLE_NUM] = {0};

/* 记录角色设备 MAC(连接命令发起时调用, mac 为 6 字节二进制) */
static void sv_bt_set_role_mac(sv_bt_role_t role, const sv_uint8_t mac[6])
{
    if (role >= SV_BT_ROLE_NUM || mac == NULL)
    {
        return;
    }
    s_bt_role_dev[role].in_use = 1;
    memcpy(s_bt_role_dev[role].addr, mac, 6);
}

/* 按 MAC 查找角色, 成功返回角色枚举值, 未匹配返回 SV_BT_ROLE_NUM */
static sv_bt_role_t sv_bt_get_role_by_addr(const sv_uint8_t addr[6])
{
    sv_uint32_t i;
    if (addr == NULL)
    {
        return SV_BT_ROLE_NUM;
    }
    for (i = 0; i < SV_BT_ROLE_NUM; i++)
    {
        if (s_bt_role_dev[i].in_use &&
            memcmp(s_bt_role_dev[i].addr, addr, 6) == 0)
        {
            return (sv_bt_role_t)i;
        }
    }
    return SV_BT_ROLE_NUM;
}

/* 按角色取出已记录的 MAC, 成功返回 SV_TRUE, 未记录返回 SV_FALSE */
static sv_bool_t sv_bt_get_role_mac(sv_bt_role_t role, sv_uint8_t mac[6])
{
    if (role >= SV_BT_ROLE_NUM || mac == NULL)
    {
        return SV_FALSE;
    }
    if (!s_bt_role_dev[role].in_use)
    {
        return SV_FALSE;
    }
    memcpy(mac, s_bt_role_dev[role].addr, 6);
    return SV_TRUE;
}

/* ======================================================================
 * HFP 通话转发 (手机 <-> 板子(中继) <-> 耳机)
 * ====================================================================== */
typedef struct
{
    uint16_t                hf_channel;      /* 手机侧(HF)通道号 */
    uint16_t                ag_channel;      /* 耳机侧(AG)通道号 */
    uint8_t                 hfp_ag_sco_state;/* AG侧SCO链路状态(0=断开,1=建立) */
    bt_notify_device_mac_t  call_audio_mac;  /* 通话语音推流目标MAC */
} hal_hfp_relay_ctx_t;

static hal_hfp_relay_ctx_t s_hal_hfp_relay_ctx =
{
    .hf_channel      = HAL_HFP_RELAY_INVALID_CHANNEL,
    .ag_channel      = HAL_HFP_RELAY_INVALID_CHANNEL,
    .hfp_ag_sco_state = 0,
};

/**
 * @brief HFP 语音转发: SCO 事件处理
 * @note  手机打电话时, HF SCO 建立 → 桥接音频 → 同时建耳机 AG SCO
 *        电话挂断时, HF SCO 断开 → 停止桥接 → 断开耳机 AG SCO
 */
static void hal_bt_hfp_relay_handle_sco(uint16_t event_id, bt_notify_device_sco_info_t *sco_info)
{
    if (sco_info == NULL) return;

    SV_LOG_INFO("[HAL_BT] HFP relay sco event:%d type:%d", event_id, sco_info->sco_type);

    switch (event_id)
    {
    case BT_NOTIFY_COMMON_SCO_CONNECTED:
    {
        hfp_audio_relay_option(&sco_info->para, 1);
        if (sco_info->sco_type == BT_NOTIFY_HFP_HF)
        {
            /* 手机侧 SCO 建立: 仅给耳机1建 SCO (通话语音只转给耳机1) */
            if (!s_hal_hfp_relay_ctx.hfp_ag_sco_state)
            {
                if (s_bt_role_dev[SV_BT_ROLE_EAR1].in_use)
                {
                    BTS2S_BD_ADDR dest_addr;
                    bt_addr_convert_to_bts((bd_addr_t *)s_bt_role_dev[SV_BT_ROLE_EAR1].addr, &dest_addr);
                    memcpy(s_hal_hfp_relay_ctx.call_audio_mac.addr,
                           s_bt_role_dev[SV_BT_ROLE_EAR1].addr, 6);
                    SV_LOG_INFO("[HAL_BT] HFP relay: connect ear1 SCO");
                    bt_hfp_connect_audio(&dest_addr);
                }
                else
                {
                    SV_LOG_INFO("[HAL_BT] HFP relay: ear1 not connected, skip SCO");
                }
            }
        }
        else if (sco_info->sco_type == BT_NOTIFY_HFP_AG)
        {
            s_hal_hfp_relay_ctx.hfp_ag_sco_state = 1;
            SV_LOG_INFO("[HAL_BT] HFP relay: ear SCO up");
        }
        break;
    }

    case BT_NOTIFY_COMMON_SCO_DISCONNECTED:
    {
        hfp_audio_relay_option(&sco_info->para, 0);
        if (sco_info->sco_type == BT_NOTIFY_HFP_HF)
        {
            /* 手机侧 SCO 断开: 断开耳机 SCO */
            if (s_hal_hfp_relay_ctx.hfp_ag_sco_state)
            {
                BTS2S_BD_ADDR dest_addr;
                bt_addr_convert_to_bts((bd_addr_t *)s_hal_hfp_relay_ctx.call_audio_mac.addr, &dest_addr);
                SV_LOG_INFO("[HAL_BT] HFP relay: disconnect ear1 SCO");
                bt_hfp_disconnect_audio(&dest_addr);
                memset(&s_hal_hfp_relay_ctx.call_audio_mac, 0,
                       sizeof(s_hal_hfp_relay_ctx.call_audio_mac));
            }
        }
        else if (sco_info->sco_type == BT_NOTIFY_HFP_AG)
        {
            s_hal_hfp_relay_ctx.hfp_ag_sco_state = 0;
            SV_LOG_INFO("[HAL_BT] HFP relay: ear SCO down");
        }
        break;
    }

    default:
        break;
    }
}

/**
 * @brief HFP 语音转发: AG 事件处理 (耳机侧)
 */
static void hal_bt_hfp_relay_handle_ag_event(uint16_t event_id, void *data)
{
    switch (event_id)
    {
    case BT_NOTIFY_AG_PROFILE_CONNECTED:
    {
        bt_notify_profile_state_info_t *info = (bt_notify_profile_state_info_t *)data;
        s_hal_hfp_relay_ctx.ag_channel = info->profile_channel;
        SV_LOG_INFO("[HAL_BT] HFP AG connected, channel=%u", (unsigned int)info->profile_channel);
        break;
    }
    case BT_NOTIFY_AG_PROFILE_DISCONNECTED:
    {
        bt_notify_profile_state_info_t *info = (bt_notify_profile_state_info_t *)data;
        if (s_hal_hfp_relay_ctx.ag_channel == info->profile_channel)
        {
            s_hal_hfp_relay_ctx.ag_channel = HAL_HFP_RELAY_INVALID_CHANNEL;
        }
        SV_LOG_INFO("[HAL_BT] HFP AG disconnected");
        break;
    }
    default:
        break;
    }
}

/**
 * @brief HFP 语音转发: HF 事件处理 (手机侧)
 */
static void hal_bt_hfp_relay_handle_hf_event(uint16_t event_id, void *data)
{
    switch (event_id)
    {
    case BT_NOTIFY_HF_PROFILE_CONNECTED:
    {
        bt_notify_profile_state_info_t *info = (bt_notify_profile_state_info_t *)data;
        s_hal_hfp_relay_ctx.hf_channel = info->profile_channel;
        SV_LOG_INFO("[HAL_BT] HFP HF connected, channel=%u", (unsigned int)info->profile_channel);
        break;
    }
    case BT_NOTIFY_HF_PROFILE_DISCONNECTED:
    {
        bt_notify_profile_state_info_t *info = (bt_notify_profile_state_info_t *)data;
        if (s_hal_hfp_relay_ctx.hf_channel == info->profile_channel)
        {
            s_hal_hfp_relay_ctx.hf_channel = HAL_HFP_RELAY_INVALID_CHANNEL;
        }
        SV_LOG_INFO("[HAL_BT] HFP HF disconnected");
        break;
    }
    default:
        break;
    }
}

/* ======================================================================
 * 双耳机对讲 (Intercom)
 *   板子作为 AG 分别与两路耳机(ear1/ear2)建立语音链路(SCO),
 *   通过 hfp_audio_relay_option() 把两路 AG SCO 的语音互相路由,
 *   实现双耳机对讲。对讲激活期间, 原"手机<->耳机通话转发"被屏蔽。
 * ====================================================================== */
typedef enum
{
    HAL_BT_INTERCOM_IDLE   = 0,
    HAL_BT_INTERCOM_ACTIVE = 1,
} hal_bt_intercom_state_t;

typedef struct
{
    hal_bt_intercom_state_t state;
    sv_uint8_t              sco_up_count;
    sv_uint8_t              ear1_mac[6];
    sv_uint8_t              ear2_mac[6];
} hal_bt_intercom_t;

static hal_bt_intercom_t s_intercom =
{
    .state        = HAL_BT_INTERCOM_IDLE,
    .sco_up_count = 0,
    .ear1_mac     = {0},
    .ear2_mac     = {0},
};

/* 前置声明: A2DP 推流恢复, 供对讲 SCO 断开分支调用 (定义见后文) */
static void hal_bt_a2dp_resume_stream(void);

/**
 * @brief 对讲 SCO 事件处理: 两路耳机 AG SCO 互桥
 */
static void hal_bt_intercom_handle_sco(uint16_t event_id,
                                       bt_notify_device_sco_info_t *sco_info)
{
    if ((sco_info == NULL) || (sco_info->sco_type != BT_NOTIFY_HFP_AG))
    {
        /* 对讲只关心板子作为 AG 与两路耳机建立的语音链路 */
        return;
    }

    if (event_id == BT_NOTIFY_COMMON_SCO_CONNECTED)
    {
        hfp_audio_relay_option(&sco_info->para, 1);
        s_intercom.sco_up_count++;
        SV_LOG_INFO("[HAL_BT] INTERCOM: ear SCO up (count=%u)",
                    (unsigned int)s_intercom.sco_up_count);
    }
    else if (event_id == BT_NOTIFY_COMMON_SCO_DISCONNECTED)
    {
        hfp_audio_relay_option(&sco_info->para, 0);
        if (s_intercom.sco_up_count > 0)
        {
            s_intercom.sco_up_count--;
        }
        SV_LOG_INFO("[HAL_BT] INTERCOM: ear SCO down (count=%u)",
                    (unsigned int)s_intercom.sco_up_count);

        /* 两路耳机 SCO 全部断开后, 恢复 A2DP 音乐推流 */
        if (s_intercom.sco_up_count == 0)
        {
            hal_bt_a2dp_resume_stream();
        }
    }
}

/* ======================================================================
 * A2DP 音乐转发 (手机 -> 板子(中继) -> 耳机)
 *   数据泵由 BT_NOTIFY_A2DP 事件驱动。
 *   使能开关 s_hal_a2dp_relay.enabled 默认关闭,
 *   但在手机(SRC)与耳机(SNK)都连上后由 hal_bt_a2dp_try_enable_and_trigger() 自动置 1。
 * ====================================================================== */
#define HAL_A2DP_RB_SIZE  (SINK_DATA_LIST_MAX_THRESHOLD * AV_MTU_SIZE)

typedef struct {
    struct rt_ringbuffer32 rb;
    uint8_t               *rb_buf;
    uint8_t                enabled;
    uint8_t                need_trigger;
} hal_a2dp_relay_t;

static uint8_t            s_hal_a2dp_rb_buf[HAL_A2DP_RB_SIZE];
static hal_a2dp_relay_t   s_hal_a2dp_relay = {
    .enabled      = 0,
    .need_trigger = 0,
    .rb_buf       = s_hal_a2dp_rb_buf,
};

/* 两端(手机SRC + 耳机SNK)都已连上时, 自动使能 A2DP 转发并触发推流 */
static void hal_bt_a2dp_try_enable_and_trigger(void)
{
    bts2s_av_inst_data *inst = bt_av_get_inst_data();
    uint8_t src_connected = 0;
    uint8_t snk_connected = 0;
    uint8_t c;

    for (c = 0; c < MAX_CONNS; c++)
    {
        if (inst->con[c].st == avconned_open || inst->con[c].st == avconned_streaming)
        {
            if (inst->con[c].cfg == AV_AUDIO_SRC)
            {
                src_connected = 1;
            }
            else if (inst->con[c].cfg == AV_AUDIO_SNK)
            {
                snk_connected = 1;
            }
        }
    }

    if (src_connected && snk_connected)
    {
        s_hal_a2dp_relay.enabled = 1;
        SV_LOG_INFO("[HAL_BT] A2DP relay auto-enabled (phone + earphone both connected)");
        for (c = 0; c < MAX_CONNS; c++)
        {
            if (inst->con[c].st == avconned_open && inst->con[c].cfg == AV_AUDIO_SRC)
            {
                if (bt_av_get_src_streaming_number() == 0)
                {
                    s_hal_a2dp_relay.need_trigger = 1;
                }
                bt_av_start_stream(c);
            }
        }
    }
}

/**
 * @brief 恢复 A2DP 双 SNK 音乐转发 (通话结束 / 双耳机对讲结束后调用)
 * @note  SCO 链路占用期间源流被协议栈挂起(st=avconned_open), SCO 断开后重启推流。
 *        无条件置 need_trigger=1, 绕过 streaming 计数异常判断;
 *        若 ringbuffer 已积累数据且源流就绪, 立即兜底启动 sharing。
 */
static void hal_bt_a2dp_resume_stream(void)
{
    uint8_t            c;
    bts2s_av_inst_data *inst;

    if (s_hal_a2dp_relay.enabled == 0)
    {
        return;
    }

    inst = bt_av_get_inst_data();

    /* 重启处于 open(被挂起)状态但未在推流的源流 */
    for (c = 0; c < MAX_CONNS; c++)
    {
        if (inst->con[c].cfg == AV_AUDIO_SRC && inst->con[c].st == avconned_open)
        {
            bt_av_start_stream(c);
        }
    }

    /* 无条件置位, 绕过 START_IND 中 streaming 计数异常导致的判断失效 */
    s_hal_a2dp_relay.need_trigger = 1;

    SV_LOG_INFO("[HAL_BT] A2DP resume stream: streaming=%u connected=%u need_trigger=%u rb=%u",
                (unsigned int)bt_av_get_src_streaming_number(),
                (unsigned int)bt_av_get_src_connected_number(),
                (unsigned int)s_hal_a2dp_relay.need_trigger,
                (unsigned int)rt_ringbuffer32_data_len(&s_hal_a2dp_relay.rb));

    /* 兜底: 若 ringbuffer 已积累数据且源流就绪, 立即启动 sharing 恢复双 SNK */
    if (s_hal_a2dp_relay.need_trigger == 1 &&
        bt_av_get_src_streaming_number() > 0 &&
        rt_ringbuffer32_data_len(&s_hal_a2dp_relay.rb) >= AV_MTU_SIZE * SINK_DATA_LIST_START_THRESHOLD &&
        bt_av_get_src_streaming_number() == bt_av_get_src_connected_number())
    {
        s_hal_a2dp_relay.need_trigger = 0;
        SV_LOG_INFO("[HAL_BT] A2DP resume sharing start...");
        bt_avsrc_sharing(&s_hal_a2dp_relay.rb);
    }
}

/* ======================================================================
 * HAL 事件缓冲(统一使用一个 buffer, 回调时填充后直接上送)
 *   sv_bluetooth_calb_data_t 为 struct 非 union, 所有字段独立存在,
 *   无需按用途拆分多个 buffer。
 * ====================================================================== */
static sv_bluetooth_event_data_t s_bt_evt;

/* HAL 层事件回调指针(由 BSP 通过 hal_bluetooth_event_callback 注册) */
static sv_bluetooth_event_callback_t s_hal_bt_callback = SV_NULL;

/* ---- BLE 上行数据通道私有变量 (统一收纳本文件数据通道文件级变量) ---- */
typedef struct {
    sv_bt_ble_data_callback_t cb;                            /* 上层数据回调(由BSP注册)    */
    sv_bt_ble_state_t         state;                         /* 通道状态                  */
    sv_uint16_t               seq;                           /* 帧序号计数器              */
    sv_uint8_t                is_power_on;                   /* BLE控制器已上电(BLE_POWER_ON_IND) */
    sv_uint8_t                is_started;                    /* 通道已启动(上层ble_start; 上电前为已登记意图) */
    sv_uint8_t                conn_idx;                      /* 当前连接索引(0xFF=未连接)  */
    sv_uint16_t               mtu;                           /* 协商后的MTU(默认23)        */
} s_hal_bt_ble_var_t;

static s_hal_bt_ble_var_t s_hal_bt_ble_var = {
    .conn_idx = HAL_BT_BLE_CONN_IDX_INVALID,
    .mtu      = 23U,
};

/* BLE 上电后初始化(注册GATT服务/起广播)所用的信号量与线程:
   该工作必须在普通线程上下文执行 —— 不能在BLE事件回调里直调(会死锁),
   原因见 hal_bt_ble_poweron_thread() 注释 */
static sv_sem_t    s_hal_bt_ble_pwr_sem;        /* 上电通知信号量 */
static sv_thread_t s_hal_bt_ble_pwr_thread;     /* 上电处理线程   */

/* ======================================================================
 * RT 蓝牙设备 (bt_device) 使用说明
 *
 * 使能 CONFIG_RT_USING_BT 后, 协议栈在组件初始化阶段注册 RT 设备 "bt_device"
 * (见 drv_bt.c / bt_rt_device.c), 蓝牙命令统一经 rt_device_control() 下发。
 * 该设备层与 bt_interface_* 是同一套协议栈(bt_sifli 内部即调用 bt_interface_*),
 * 只是多了一层 RT 设备抽象, 因此命令语义与参数完全一致。
 *
 * 下列能力 bt_device 未暴露, 仍直调 SDK 接口:
 *   1) A2DP 音乐中继     : bt_avsrc_sharing() / bt_av_get_inst_data()
 *   2) HFP 语音转发/对讲 : hfp_audio_relay_option() / bt_hfp_connect_audio()
 *   3) 配对表查询/清除   : bt_cm_get_bonded_dev() / bt_cm_delete_bonded_devs()
 *   4) 按 MAC 的连接/断开: 板子作 HF/Sink 还是 AG/Source 由应用层显式指定
 *
 * 注意: bt_device 只提供控制命令, 不提供事件; 事件仍由
 *       bt_interface_register_bt_event_notify_callback() 上报(原因见 hal_bluetooth_init())。
 *       另外 BT_CONTROL_GET_BT_MAC 是同步返回且不产生事件, 故本机 MAC 查询处需自行补发事件。
 * ====================================================================== */
#ifndef BT_DEVICE_NAME
#define BT_DEVICE_NAME                "bt_device"   /* RT 蓝牙设备注册名 (见 drv_bt.c) */
#endif

/* RT 蓝牙设备句柄: 由 hal_bluetooth_init() 获取, 所有蓝牙命令经 rt_device_control() 下发 */
static rt_device_t s_bt_dev = SV_NULL;  /* 未注册 RT 蓝牙设备时为 SV_NULL, 由 init 打印错误 */

/* ======================================================================
 * PBAP 电话本 / 通话记录状态跟踪
 *   不缓存 vcard 数据, 每条 VCARD_ITEM_IND 直接通过 s_bt_evt 回调上送
 * ====================================================================== */
typedef enum {
    SV_BT_PBAP_ST_DISCONNECTED = 0,
    SV_BT_PBAP_ST_CONNECTED,
    SV_BT_PBAP_ST_SET_PATH,
    SV_BT_PBAP_ST_READY,
    SV_BT_PBAP_ST_PULLING
} sv_bt_pbap_state_t;

typedef struct {
    sv_bt_pbap_state_t  state;
    sv_uint8_t          addr[6];
    sv_uint8_t          connected;
    sv_uint8_t          pending_request;   /* 1=连接成功后自动发起 request_book */
    sv_uint8_t          pending_repos;
    sv_uint8_t          pending_phonebook;
} hal_bt_pbap_t;

static hal_bt_pbap_t s_hal_bt_pbap = {
    .state             = SV_BT_PBAP_ST_DISCONNECTED,
    .addr              = {0},
    .connected         = 0,
    .pending_request   = 0,
    .pending_repos     = 0,
    .pending_phonebook = 0
};

/* 触发真正的 pull_pb */
static void hal_bt_pbap_pull(void)
{
    bt_pbap_pb_info pull_info;   /* PBAP 拉取参数: 仓库 / 电话本对象 / 最大条目数 */

    if (s_hal_bt_pbap.state != SV_BT_PBAP_ST_READY)
    {
        SV_LOG_INFO("[HAL_BT] PBAP PULL ignored: state=%u (need set_pb first)",
                    (unsigned int)s_hal_bt_pbap.state);
        return;
    }

    s_hal_bt_pbap.state = SV_BT_PBAP_ST_PULLING;
    SV_LOG_INFO("[HAL_BT] PBAP PULL: repos=%u book=%u",
                (unsigned int)s_hal_bt_pbap.pending_repos,
                (unsigned int)s_hal_bt_pbap.pending_phonebook);

    pull_info.repos      = (pbap_phone_repository_t)s_hal_bt_pbap.pending_repos;
    pull_info.phone_book = (pbap_phone_book_t)s_hal_bt_pbap.pending_phonebook;
    pull_info.max_size   = (sv_uint16_t)0xFFFF;   /* 0xFFFF = 不限制条目数 */
    (void)rt_device_control(s_bt_dev, BT_CONTROL_PBAP_PULL_PB, &pull_info);
}

/* ======================================================================
 * 内部处理函数 (Internal Handler Functions)
 * ====================================================================== */

/* ---- BLE 上行数据通道内部函数声明 (实现见文件末尾"BLE 上行数据通道实现"小节) ---- */
static void hal_bt_ble_adv_start(void);
static void hal_bt_ble_adv_stop(void);

/**
 * @brief 上报 BLE 通道状态 (状态发生迁移时调用)
 * @note 以当前 s_hal_bt_ble_var.state 组装 SV_BT_EVENT_BLE_STATE 事件上送;
 *       上层未注册事件回调时静默丢弃(状态本身已在 HAL 内部生效)
 * @note 与其它上报点一样复用 s_bt_evt 缓冲(见文件内"HAL 事件缓冲"说明)
 * @note 本函数不做阻塞操作, 可在 BLE 协议栈回调上下文中调用
 */
static void hal_bt_ble_report_state(void)
{
    if (s_hal_bt_callback == SV_NULL) {
        return;
    }

    (void)memset(&s_bt_evt, 0, sizeof(s_bt_evt));
    s_bt_evt.event                   = SV_BT_EVENT_BLE_STATE;
    s_bt_evt.data.ble_state.state    = s_hal_bt_ble_var.state;
    s_bt_evt.data.ble_state.is_valid = 1U;
    /* MTU 随状态一起上报: 上层据此判断"链路握手(MTU 协商)是否完成",
       未完成时不得发超过单包容量的帧 */
    s_bt_evt.data.ble_state.mtu      = s_hal_bt_ble_var.mtu;

    SV_LOG_INFO("[HAL_BT] ble state report: state=%u conn_idx=%u mtu=%u\r\n",
                (unsigned int)s_hal_bt_ble_var.state,
                (unsigned int)s_hal_bt_ble_var.conn_idx,
                (unsigned int)s_hal_bt_ble_var.mtu);

    s_hal_bt_callback(&s_bt_evt);
}

/**
 * @brief BLE 上电后初始化线程 (注册 GATT 服务 + 起广播)
 * @param arg 未使用
 * @note !!! 本工作必须在线程上下文执行, 严禁在 BLE 事件回调里直调 !!!
 *       原因: sibles_register_svc_128() / sibles_advertising_* 是
 *       "sifli_msg_send() + sifli_sem_take() 等协议栈回执" 的同步调用,
 *       而回执(sifli_sem_release)由 sifli_mbox_process() 处理; 同时
 *       BLE_POWER_ON_IND 又正是 sifli_mbox_process() 在处理
 *       SIBLES_SVC_READY_IND 时同步派发出来的(bf0_sibles.c:675
 *       ble_event_publish ← :663 SIBLES_SVC_READY_IND / :693 SIBLES_SVC_RSP)。
 *       在回调里直调 = 等自己这条任务返回 = 永久阻塞。
 *       现象: "BLE power on" 日志后戛然而止、无广播、不复位、手机搜不到设备。
 */
static void hal_bt_ble_poweron_thread(void *arg)
{
    (void)arg;

    while (1) {
        if (sv_sem_take(s_hal_bt_ble_pwr_sem) != SV_OS_OK) {
            continue;
        }

        if (s_hal_bt_ble_var.is_power_on == 0U) {
            continue;
        }

        SV_LOG_INFO("[HAL_BT] poweron task: register GATT svc...\r\n");
        ble_serial_tran_init();      /* 同步: 内部等协议栈回执 */
        SV_LOG_INFO("[HAL_BT] poweron task: GATT svc registered\r\n");

        if (s_hal_bt_ble_var.is_started != 0U) {
            hal_bt_ble_adv_start();  /* 同步: 内部等协议栈回执 */
            s_hal_bt_ble_var.state = SV_BT_BLE_STATE_ADV;
            hal_bt_ble_report_state();
        } else {
            SV_LOG_INFO("[HAL_BT] poweron task: channel not started, keep idle\r\n");
        }
    }
}

/**
 * @brief BLE 事件处理 (在 BLE 任务上下文中调用)
 * @param event_id 事件ID
 * @param data     事件数据指针 (类型随 event_id 而定)
 * @param len      数据长度 (未使用)
 * @param context  上下文 (未使用)
 * @return 0
 * @note 仅维护 BLE 上行数据通道的连接态/MTU 等通道信息, 不涉及显示(显示由上层负责);
 *       上行数据本体由串行传输服务回调处理(见 hal_bluetooth_ble_serial_tran_callback)
 */
static int hal_ble_event_handler(uint16_t event_id, uint8_t *data,
                                uint16_t len, uint32_t context)
{
    (void)len;
    (void)context;

    switch (event_id)
    {
    case BLE_POWER_ON_IND:
        s_hal_bt_ble_var.is_power_on = 1U;
        s_hal_bt_ble_var.mtu         = 23U;
        SV_LOG_INFO("[HAL_BT] BLE power on\r\n");

        /* 只发信号量通知; 真正的"注册GATT服务 + 起广播"交由
           hal_bt_ble_poweron_thread 在线程上下文执行.
           本回调运行在协议栈任务里(sifli_mbox_process 同步派发), 在此直调
           sibles 同步接口 = 自己等自己 → 永久阻塞(详见线程函数注释) */
        if (s_hal_bt_ble_pwr_sem.handle != SV_OS_NULL) {
            (void)sv_sem_release(s_hal_bt_ble_pwr_sem);
        } else {
            SV_LOG_INFO("[HAL_BT] BLE power on: poweron task missing, cannot init!\r\n");
        }
        break;

    case BLE_GAP_CONNECTED_IND:
    {
        ble_gap_connect_ind_t *ind = (ble_gap_connect_ind_t *)data;

        s_hal_bt_ble_var.conn_idx = ind->conn_idx;
        /* 新连接 = MTU **尚未协商**: 必须复位为默认 23, 等 SIBLES_MTU_EXCHANGE_IND
           再更新。否则重连时会沿用上一次连接的 mtu(247) → 上层门禁误判"已协商"
           → 立刻发 27B 的 CMD 70 → 实际单包仍只有 20B → 走 SDK 分片 → 堆损坏
           (实机 2026-10-19 复现: 首次连接正常, 断开重连后第一次发 70 即崩) */
        s_hal_bt_ble_var.mtu      = 23U;
        s_hal_bt_ble_var.state    = SV_BT_BLE_STATE_STREAMING;
        SV_LOG_INFO("[HAL_BT] BLE connected: conn_idx=%d interval=%d (mtu reset -> 23)\r\n",
                    (int)ind->conn_idx, (int)ind->con_interval);
        hal_bt_ble_report_state();

        /* 请求高速连接参数(15ms档), 保证大帧数据的吞吐 */
        ble_gap_update_conn_param(BLE_GAP_CREATE_UPDATE_CONN_PARA(
            ind->conn_idx, HAL_BT_BLE_CONN_INTERVAL, HAL_BT_BLE_CONN_INTERVAL, 0, 500));
        break;
    }

    case BLE_GAP_DISCONNECTED_IND:
    {
        ble_gap_disconnected_ind_t *ind = (ble_gap_disconnected_ind_t *)data;

        s_hal_bt_ble_var.conn_idx = HAL_BT_BLE_CONN_IDX_INVALID;
        /* 断连后本连接的 MTU 作废: 复位为默认 23, 下次连接必须重新协商
           (双保险: 连接事件里也会复位, 便于日志与状态始终自洽) */
        s_hal_bt_ble_var.mtu      = 23U;
        /* 广播配置为 is_auto_restart, 断开后会自动重新广播; 未启动则回空闲 */
        s_hal_bt_ble_var.state = (s_hal_bt_ble_var.is_started != 0U) ?
                                 SV_BT_BLE_STATE_ADV : SV_BT_BLE_STATE_IDLE;
        SV_LOG_INFO("[HAL_BT] BLE disconnected: reason=%d (mtu reset -> 23)\r\n", (int)ind->reason);
        hal_bt_ble_report_state();
        break;
    }

    case BLE_GAP_UPDATE_CONN_PARAM_IND:
    {
        ble_gap_update_conn_param_ind_t *ind = (ble_gap_update_conn_param_ind_t *)data;

        SV_LOG_INFO("[HAL_BT] BLE conn param updated: interval=%d\r\n", (int)ind->con_interval);
        break;
    }

    case SIBLES_MTU_EXCHANGE_IND:
    {
        sibles_mtu_exchange_ind_t *ind = (sibles_mtu_exchange_ind_t *)data;

        s_hal_bt_ble_var.mtu = ind->mtu;
        SV_LOG_INFO("[HAL_BT] BLE MTU exchanged: mtu=%d\r\n", (int)ind->mtu);
        /* MTU 到位 = 链路握手完成: 立即再上报一次状态, 上层据此放开大帧上报。
           (连接事件先到、MTU 交换后到是常态时序: 只报"已连接"会让上层误以为
           单包容量已够, 见 2026-10-19 27B 帧走 SDK 分片导致堆损坏的复盘) */
        hal_bt_ble_report_state();
        break;
    }

    default:
        break;
    }

    return 0;
}

/* 订阅 BLE 事件(上电/GAP连接断开/连接参数/MTU): 维护 BLE 上行数据通道状态 */
BLE_EVENT_REGISTER(hal_ble_event_handler, 0);
/**
 * @brief AVRCP 媒体事件处理函数
 *
 * @details 由 sv_bt_interface_event_handler 在 type==BT_NOTIFY_AVRCP 时调用,
 *          把对端(手机)回送的播放状态/音量/曲目/进度等事件落到 s_bt_media, 并打印日志。
 *
 * @param[in]     event_id   AVRCP 通知事件 ID
 * @param[in]     data       事件数据指针 (可为 NULL, 由各分支自行判断)
 * @param[in]     data_len   事件数据长度 (字节)
 *
 * @return 0 表示处理完成 (当前实现恒返回 0)
 * @retval 0 成功处理
 */
static int hal_bt_avrcp_event_handler(uint16_t event_id,
                                     uint8_t *data, uint16_t data_len)
{
    (void)data_len;

    switch (event_id)
    {
    /* 播放状态变化: data[0] = 0停止/1播放/2暂停 */
    case BT_NOTIFY_AVRCP_PLAY_STATUS:
    {
        if (data != NULL) {
            sv_uint8_t st = data[0];
            SV_LOG_INFO("[HAL_BT] AVRCP play_status=%d", (int)st);
            (void)memset(&s_bt_evt, 0, sizeof(s_bt_evt));
            s_bt_evt.event = SV_BT_EVENT_MEDIA_STATUS;
            s_bt_evt.data.media_status.status = (st <= (sv_uint8_t)SV_BT_MEDIA_PAUSED)
                                              ? (sv_bt_media_status_t)st
                                              : SV_BT_MEDIA_STOPPED;
            return 1;
        }
        break;
    }

    /* 音乐详情: 歌名 + 歌手 */
    case BT_NOTIFY_AVRCP_MUSIC_DETAIL_INFO:
    {
        bt_notify_avrcp_music_detail_t *detail = (bt_notify_avrcp_music_detail_t *)data;
        if (detail != NULL) {
            SV_LOG_INFO("[HAL_BT] AVRCP song=\"%s\" singer=\"%s\"",
                        detail->detail_info.song_name.song_name,
                        detail->detail_info.singer_name.singer_name);
            (void)memset(&s_bt_evt, 0, sizeof(s_bt_evt));
            s_bt_evt.event = SV_BT_EVENT_LYRICS;
            /* 歌名/歌手: 拷贝到定长静态数组, 超出上限则截断 (已 memset, 保证以 '\0' 结尾) */
            (void)strncpy((char *)s_bt_evt.data.lyrics.song_name,
                          detail->detail_info.song_name.song_name,
                          SV_BT_LYRICS_TEXT_MAX_LEN - 1U);
            (void)strncpy((char *)s_bt_evt.data.lyrics.singer_name,
                          detail->detail_info.singer_name.singer_name,
                          SV_BT_LYRICS_TEXT_MAX_LEN - 1U);
            s_bt_evt.data.lyrics.song_len    = (sv_uint32_t)strlen((char *)s_bt_evt.data.lyrics.song_name);
            s_bt_evt.data.lyrics.singer_len  = (sv_uint32_t)strlen((char *)s_bt_evt.data.lyrics.singer_name);
            s_bt_evt.data.lyrics.total_time   = 0U;  /* 标准 AVRCP 不提供总时长 */
            s_bt_evt.data.lyrics.cur_time     = 0U;
            return 1;
        }
        break;
    }

    /* 播放进度: 单位 ms, 通过 SV_BT_EVENT_LYRICS 的 cur_time 上报 */
    case BT_NOTIFY_AVRCP_SONG_PROGREAS_STATUS:
    {
        if (data != NULL && data_len >= (uint16_t)sizeof(sv_uint32_t))
        {
            sv_uint32_t prog_ms = *((sv_uint32_t *)data);
            SV_LOG_INFO("[HAL_BT] AVRCP progress: %u ms", (unsigned int)prog_ms);
            (void)memset(&s_bt_evt, 0, sizeof(s_bt_evt));
            s_bt_evt.event = SV_BT_EVENT_LYRICS;
            s_bt_evt.data.lyrics.cur_time = prog_ms;
            return 1;
        }
        break;
    }
    default:
        break;
    }

    return 0;
}
/**
 * @brief PBAP 电话本/通话记录事件处理函数
 *
 * @details 由 sv_bt_interface_event_handler 在 type==BT_NOTIFY_PBAP 时调用,
 *          处理 PBAP 通道连接/断开、set_path 确认、vcard 条目回送及电话本拉取完成等事件,
 *          并将联系人/通话记录条目缓存到 s_bt_pbap。
 *
 * @param[in]     event_id   PBAP 通知事件 ID
 * @param[in]     data       事件数据指针 (可为 NULL, 由各分支自行判断)
 * @param[in]     data_len   事件数据长度 (字节)
 *
 * @return 0 表示处理完成 (当前实现恒返回 0)
 * @retval 0 成功处理
 */
static int hal_bt_pbap_event_handler(uint16_t event_id, uint8_t *data, uint16_t data_len)
{
    (void)data_len;

    switch (event_id)
    {
    case BT_NOTIFY_PBAP_PROFILE_CONNECTED:
    {
        bt_notify_profile_state_info_t *st = (bt_notify_profile_state_info_t *)data;
        if (st == NULL) break;
        s_hal_bt_pbap.state     = SV_BT_PBAP_ST_CONNECTED;
        s_hal_bt_pbap.connected = 1;
        memcpy(s_hal_bt_pbap.addr, st->mac.addr, 6);
        SV_LOG_INFO("[HAL_BT] PBAP CONNECTED: %02X:%02X:%02X:%02X:%02X:%02X",
                    st->mac.addr[0], st->mac.addr[1], st->mac.addr[2],
                    st->mac.addr[3], st->mac.addr[4], st->mac.addr[5]);
        /* 回调上传 PBAP 连接状态 */
        (void)memset(&s_bt_evt, 0, sizeof(s_bt_evt));
        s_bt_evt.event = SV_BT_EVENT_PBAP_STAT;
        s_bt_evt.data.pbap_stat.connected = 1U;
        s_bt_evt.data.pbap_stat.is_valid  = 1U;
        /* 连接成功后, 如果有 pending_request 则自动发起 set_pb */
        if (s_hal_bt_pbap.pending_request) {
            bt_pbap_pb_set_t set;   /* PBAP 设置电话本路径参数: 仓库 / 电话本对象 */

            set.repos      = (pbap_phone_repository_t)s_hal_bt_pbap.pending_repos;
            set.phone_book = (pbap_phone_book_t)s_hal_bt_pbap.pending_phonebook;
            SV_LOG_INFO("[HAL_BT] PBAP auto set_pb: repos=%u book=%u",
                        (unsigned int)set.repos, (unsigned int)set.phone_book);
            s_hal_bt_pbap.pending_repos     = (sv_uint8_t)set.repos;
            s_hal_bt_pbap.pending_phonebook = (sv_uint8_t)set.phone_book;
            s_hal_bt_pbap.state = SV_BT_PBAP_ST_SET_PATH;
            (void)rt_device_control(s_bt_dev, BT_CONTROL_PBAP_SET_PB, &set);
            s_hal_bt_pbap.pending_request = 0;
        }
        return 1;
    }

    case BT_NOTIFY_PBAP_PROFILE_DISCONNECTED:
    {
        bt_notify_profile_state_info_t *st = (bt_notify_profile_state_info_t *)data;
        s_hal_bt_pbap.state     = SV_BT_PBAP_ST_DISCONNECTED;
        s_hal_bt_pbap.connected = 0;
        if (st != NULL) {
            SV_LOG_INFO("[HAL_BT] PBAP DISCONNECTED: %02X:%02X:%02X:%02X:%02X:%02X res=%u",
                        st->mac.addr[0], st->mac.addr[1], st->mac.addr[2],
                        st->mac.addr[3], st->mac.addr[4], st->mac.addr[5],
                        (unsigned int)st->res);
        } else {
            SV_LOG_INFO("[HAL_BT] PBAP DISCONNECTED");
        }
        /* 回调上传 PBAP 断开状态 */
        (void)memset(&s_bt_evt, 0, sizeof(s_bt_evt));
        s_bt_evt.event = SV_BT_EVENT_PBAP_STAT;
        s_bt_evt.data.pbap_stat.connected = 0U;
        s_bt_evt.data.pbap_stat.is_valid  = 1U;
        return 1;
    }

    case BT_NOTIFY_PBAP_SET_PATH_CFM:
    {
        s_hal_bt_pbap.state = SV_BT_PBAP_ST_READY;
        SV_LOG_INFO("[HAL_BT] PBAP SET_PATH_CFM: ready, repos=%u book=%u",
                    (unsigned int)s_hal_bt_pbap.pending_repos,
                    (unsigned int)s_hal_bt_pbap.pending_phonebook);
        /* set_pb 完成后自动触发 pull */
        hal_bt_pbap_pull();
        break;
    }

    case BT_NOTIFY_PBAP_VCARD_ITEM_IND:
    {
        bt_notify_pbap_vcard_item_t *v = (bt_notify_pbap_vcard_item_t *)data;
        if (v == NULL) break;

        (void)memset(&s_bt_evt, 0, sizeof(s_bt_evt));

        if (v->phone_book == PBAP_PB)
        {
            /* 电话本(联系人): name + number */
            sv_uint8_t copy_len;

            s_bt_evt.event = SV_BT_EVENT_PBAP_PHONEBOOK;

            copy_len = (v->vcard_name_len > (SV_BT_PBAP_FIELD_MAX_LEN - 1U))
                     ? (SV_BT_PBAP_FIELD_MAX_LEN - 1U) : v->vcard_name_len;
            memcpy(s_bt_evt.data.call_book.name, v->vcard_name, copy_len);
            s_bt_evt.data.call_book.name[copy_len] = '\0';

            copy_len = (v->vcard_number_len > (SV_BT_PBAP_FIELD_MAX_LEN - 1U))
                     ? (SV_BT_PBAP_FIELD_MAX_LEN - 1U) : v->vcard_number_len;
            memcpy(s_bt_evt.data.call_book.number, v->vcard_number, copy_len);
            s_bt_evt.data.call_book.number[copy_len] = '\0';

            s_bt_evt.data.call_book.is_invalid = 0;

            SV_LOG_INFO("[HAL_BT] PBAP PHONEBOOK: name=%s number=%s",
                        s_bt_evt.data.call_book.name,
                        s_bt_evt.data.call_book.number);
        }
        else
        {
            /* 通话记录: name + number + time */
            sv_uint8_t copy_len;

            s_bt_evt.event = SV_BT_EVENT_PBAP_CALLLOG;

            copy_len = (v->vcard_name_len > (SV_BT_PBAP_FIELD_MAX_LEN - 1U))
                     ? (SV_BT_PBAP_FIELD_MAX_LEN - 1U) : v->vcard_name_len;
            memcpy(s_bt_evt.data.call_record.name, v->vcard_name, copy_len);
            s_bt_evt.data.call_record.name[copy_len] = '\0';

            copy_len = (v->vcard_number_len > (SV_BT_PBAP_FIELD_MAX_LEN - 1U))
                     ? (SV_BT_PBAP_FIELD_MAX_LEN - 1U) : v->vcard_number_len;
            memcpy(s_bt_evt.data.call_record.number, v->vcard_number, copy_len);
            s_bt_evt.data.call_record.number[copy_len] = '\0';

            copy_len = (v->vcard_time_len > (SV_BT_PBAP_FIELD_MAX_LEN - 1U))
                     ? (SV_BT_PBAP_FIELD_MAX_LEN - 1U) : v->vcard_time_len;
            memcpy(s_bt_evt.data.call_record.time, v->vcard_time, copy_len);
            s_bt_evt.data.call_record.time[copy_len] = '\0';

            s_bt_evt.data.call_record.is_invalid = 0;

            SV_LOG_INFO("[HAL_BT] PBAP CALLLOG: name=%s number=%s time=%s",
                        s_bt_evt.data.call_record.name,
                        s_bt_evt.data.call_record.number,
                        s_bt_evt.data.call_record.time);
        }
        return 1;
    }

    case BT_NOTIFY_PBAP_PULL_PB_CMPL:
    {
        bt_notify_pbap_vcard_item_cmpl_t *cmpl = (bt_notify_pbap_vcard_item_cmpl_t *)data;
        s_hal_bt_pbap.state = SV_BT_PBAP_ST_CONNECTED;

        if (cmpl != NULL) {
            SV_LOG_INFO("[HAL_BT] PBAP PULL_PB_CMPL: book=%u res=%u",
                        (unsigned int)cmpl->phone_book, (unsigned int)cmpl->res);
        } else {
            SV_LOG_INFO("[HAL_BT] PBAP PULL_PB_CMPL");
        }
        break;
    }

    default:
        break;
    }
    return 0;
}
/* COMMON 通用事件处理: 由 sv_bt_interface_event_handler 在 type==BT_NOTIFY_COMMON 时调用。
 * 负责经典蓝牙协议栈/连接/搜索/本机信息等"非媒体"通用事件。涉及的核心状态与功能:
 *   栈状态    : s_bt_stack_ready          — 协议栈就绪/关闭标志
 *   搜索结果  : sv_bt_scan_result_t / sv_bt_recv_scan_result() / sv_bt_recv_scan_done()
 *               — 设备发现上报与搜索完成回调
 *   本机信息  : LOCAL_NAME_RSP / LOCAL_ADDR_RSP — 打印本机名称与地址
 *   连接状态  : s_bt_status (link_type/connected/addr/...) + sv_bt_conn_list_add/remove/...
 *               — ACL 连接/断开维护连接表与状态
 *   信号强度  : s_bt_status.rssi_classic / sv_bt_conn_list_update_rssi_by_addr()
 *               — 本地 RSSI 查询回包处理 */
/**
 * @brief COMMON 通用事件处理 — 仅填充 s_bt_evt, 不直接回调
 * @return 1=已填充事件数据(需要上层回调)  0=未填充(无需回调)
 */
static int hal_bt_common_event_handler(uint16_t event_id,
                                      uint8_t *data, uint16_t data_len)
{
    sv_int32_t need_callback = 0;

    switch (event_id)
    {
    /* 本机名称查询回包 */
    case BT_NOTIFY_COMMON_LOCAL_NAME_RSP:
    {
        if (data != NULL && data_len > 0)
        {
            sv_uint32_t copy_len = (data_len < (sizeof(s_bt_evt.data.local_name.name) - 1))
                                 ? data_len : (sizeof(s_bt_evt.data.local_name.name) - 1);
            (void)memset(&s_bt_evt, 0, sizeof(s_bt_evt));
            s_bt_evt.event = SV_BT_EVENT_LOCAL_NAME;
            memcpy(s_bt_evt.data.local_name.name, data, copy_len);
            s_bt_evt.data.local_name.name[copy_len] = '\0';
            s_bt_evt.data.local_name.is_valid = 1;
            need_callback = 1;
        }
        break;
    }

    /* 本机地址查询回包 */
    case BT_NOTIFY_COMMON_LOCAL_ADDR_RSP:
    {
        if (data != NULL && data_len >= 6)
        {
            sv_uint8_t i;

            (void)memset(&s_bt_evt, 0, sizeof(s_bt_evt));
            s_bt_evt.event = SV_BT_EVENT_LOCAL_MAC;
            /* SDK 回包按小端存放(addr[0]=地址最低字节), 统一转成标准显示顺序(高位在前) */
            for (i = 0U; i < 6U; i++)
            {
                s_bt_evt.data.local_mac.mac[i] = data[5U - i];
            }
            s_bt_evt.data.local_mac.is_valid = 1;
            need_callback = 1;
        }
        break;
    }

    /* ACL 连接成功: 匹配角色, 填充连接状态 */
    case BT_NOTIFY_COMMON_ACL_CONNECTED:
    {
        bt_notify_device_acl_conn_info_t *acl_info = (bt_notify_device_acl_conn_info_t *)data;
        sv_bt_role_t                      role;
        if (acl_info == NULL)
        {
            break;
        }

        role = sv_bt_get_role_by_addr(acl_info->mac.addr);
        if (role >= SV_BT_ROLE_NUM)
        {
            break;
        }

        (void)memset(&s_bt_evt, 0, sizeof(s_bt_evt));
        if (role == SV_BT_ROLE_PHONE)
        {
            s_bt_evt.event = SV_BT_EVENT_CONNECT_PHONE;
            s_bt_evt.data.phone_conn.status   = 1U;
            s_bt_evt.data.phone_conn.is_valid = 1U;
        }
        else if (role == SV_BT_ROLE_EAR1)
        {
            s_bt_evt.event = SV_BT_EVENT_CONNECT_EAR1;
            s_bt_evt.data.ear1_conn.status   = 1U;
            s_bt_evt.data.ear1_conn.is_valid = 1U;
            SV_LOG_INFO("[HAL_BT] ear1 connected: MAC=%02X:%02X:%02X:%02X:%02X:%02X",
                        acl_info->mac.addr[0], acl_info->mac.addr[1], acl_info->mac.addr[2],
                        acl_info->mac.addr[3], acl_info->mac.addr[4], acl_info->mac.addr[5]);
        }
        else
        {
            s_bt_evt.event = SV_BT_EVENT_CONNECT_EAR2;
            s_bt_evt.data.ear2_conn.status   = 1U;
            s_bt_evt.data.ear2_conn.is_valid = 1U;
            SV_LOG_INFO("[HAL_BT] ear2 connected: MAC=%02X:%02X:%02X:%02X:%02X:%02X",
                        acl_info->mac.addr[0], acl_info->mac.addr[1], acl_info->mac.addr[2],
                        acl_info->mac.addr[3], acl_info->mac.addr[4], acl_info->mac.addr[5]);
        }
        need_callback = 1;
        break;
    }

    /* ACL 断开: 匹配角色, 填充断开状态 */
    case BT_NOTIFY_COMMON_ACL_DISCONNECTED:
    {
        bt_notify_device_base_info_t *device_info = (bt_notify_device_base_info_t *)data;
        sv_bt_role_t                  role;
        if (device_info == NULL)
        {
            break;
        }

        role = sv_bt_get_role_by_addr(device_info->mac.addr);
        if (role >= SV_BT_ROLE_NUM)
        {
            break;
        }

        (void)memset(&s_bt_evt, 0, sizeof(s_bt_evt));
        if (role == SV_BT_ROLE_PHONE)
        {
            s_bt_evt.event = SV_BT_EVENT_DISCONN_PHONE;
            s_bt_evt.data.phone_conn.status   = 0U;
            s_bt_evt.data.phone_conn.is_valid = 1U;
        }
        else if (role == SV_BT_ROLE_EAR1)
        {
            s_bt_evt.event = SV_BT_EVENT_DISCONN_EAR1;
            s_bt_evt.data.ear1_conn.status   = 0U;
            s_bt_evt.data.ear1_conn.is_valid = 1U;
        }
        else
        {
            s_bt_evt.event = SV_BT_EVENT_DISCONN_EAR2;
            s_bt_evt.data.ear2_conn.status   = 0U;
            s_bt_evt.data.ear2_conn.is_valid = 1U;
        }
        need_callback = 1;
        break;
    }

    /* 设备发现指示: 解析远端 MAC/RSSI/名称, 填充扫描结果列表第一条 */
    case BT_NOTIFY_COMMON_DISCOVER_IND:
    {
        bt_notify_remote_device_info_t *info = (bt_notify_remote_device_info_t *)data;
        sv_bt_event_scan_data_t        *item;
        sv_uint32_t                     name_len;
        sv_uint32_t                     cod_major;

        if (info == NULL)
        {
            break;
        }

        (void)memset(&s_bt_evt, 0, sizeof(s_bt_evt));
        s_bt_evt.event = SV_BT_EVENT_SCAN_RESULT;
        item = &s_bt_evt.data.scan;

        (void)snprintf((char *)item->mac,
                       sizeof(item->mac),
                       "%02X:%02X:%02X:%02X:%02X:%02X",
                       info->mac.addr[0], info->mac.addr[1],
                       info->mac.addr[2], info->mac.addr[3],
                       info->mac.addr[4], info->mac.addr[5]);
        item->rssi = (sv_int8_t)info->rssi;

        /* 根据 dev_cls (Class of Device) 判断设备角色 */
        cod_major = (info->dev_cls & 0x1F00U) >> 8U;
        if (cod_major == 0x02U) {
            item->dev_role = SV_BT_DEV_ROLE_PHONE;
        } else if (cod_major == 0x04U) {
            item->dev_role = SV_BT_DEV_ROLE_EARPHONE;
        } else {
            item->dev_role = SV_BT_DEV_ROLE_UNKNOWN;
        }

        name_len = 0U;
        while (name_len < (sizeof(item->name) - 1U) &&
               info->bt_name[name_len] != '\0')
        {
            name_len++;
        }
        if (name_len > 0U)
        {
            memcpy(item->name, info->bt_name, name_len);
            item->name[name_len] = '\0';
        }
        else
        {
            item->name[0] = '\0';
        }
        item->is_valid = 1U;
        need_callback = 1;
        SV_LOG_INFO("[HAL_BT] discover mac=%s name=%s rssi=%d cb=%p",
                    item->mac, item->name, (int)item->rssi, (void *)s_hal_bt_callback);
        break;
    }

    /* 搜索完成 */
    case BT_NOTIFY_COMMON_INQUIRY_CMP:
    {
        SV_LOG_INFO("[HAL_BT] inquiry completed");
        break;
    }

    default:
        break;
    }

    return need_callback;
}


/**
 * @brief 经典蓝牙 notify 事件分发器 — 仅按通知大类(type)路由, 不做具体业务逻辑
 *
 * 协议栈只提供一个统一入口, COMMON / AVRCP / A2DP / HFP / GATT 等大类的事件统一进入本回调。
 * 不同大类的 event_id 数值各自独立编号, 可能重叠, 因此必须先按 type 分大类, 再各自 switch。
 *
 * 路由规则:
 *   BT_NOTIFY_AVRCP  -> sv_bt_avrcp_event_handler   (媒体播放/音量/进度等)
 *   BT_NOTIFY_COMMON -> sv_bt_common_event_handler   (栈/连接/搜索/本机信息等通用事件)
 *   其余大类(HFP/A2DP/GATT/HID/SPP/PAN...) 暂不处理, 直接 return 0
 */
/**
 * @brief A2DP 音乐转发事件处理 (手机↔耳机中继)
 *
 * 参照 sv_bt_a2dp_event_handler 实现, 处理 CONNECT/DISCONNECT/START/SUSPEND/DATA 事件
 */
static void hal_bt_a2dp_event_handler(uint16_t event_id,
                                      uint8_t *data, uint16_t data_len)
{
    (void)data_len;

    switch (event_id)
    {
    /* A2DP profile 连接 */
    case BT_NOTIFY_A2DP_PROFILE_CONNECTED:
    {
        bt_notify_profile_state_info_t *info = (bt_notify_profile_state_info_t *)data;
        if (info == NULL) break;
        if (info->res != BTS2_SUCC) {
            SV_LOG_INFO("[HAL_BT] A2DP connect error res=%d", (int)info->res);
            break;
        }
        if (info->profile_role == AV_AUDIO_SRC) {
            SV_LOG_INFO("[HAL_BT] A2DP source(earphone) connected");
#if 0
            /* iOS 兼容: 若板子是 Slave 则切换为 Master, 否则 A2DP 中继延迟/不同步 */
            {
                bt_cm_device_manager_t *cm = bt_cm_get_env();
                BTS2S_BD_ADDR bd_addr;
                bt_addr_convert_to_bts((bd_addr_t *)&info->mac, &bd_addr);
                bt_cm_dev_acl_info_t *conn = bt_cm_get_conn_by_addr(cm, &bd_addr);
                if (conn && conn->info.role == BT_LINK_SLAVE) {
                    bt_wr_link_policy(&bd_addr, 0x05);
                    bt_send_switch_role(&bd_addr, 0);
                    SV_LOG_INFO("[HAL_BT] A2DP SRC role switch to master");
                }
            }
#endif
            uint8_t c;
            uint8_t should_trigger = 0;
            bts2s_av_inst_data *inst = bt_av_get_inst_data();
            for (c = 0; c < MAX_CONNS; c++) {
                if (inst->con[c].st == avconned_streaming && inst->con[c].cfg == AV_AUDIO_SNK) {
                    should_trigger = 1;
                    break;
                }
            }
            if (should_trigger && s_hal_a2dp_relay.enabled) {
                for (c = 0; c < MAX_CONNS; c++) {
                    if (inst->con[c].st == avconned_open && inst->con[c].cfg == AV_AUDIO_SRC) {
                        if (bt_av_get_src_streaming_number() == 0)
                            s_hal_a2dp_relay.need_trigger = 1;
                        bt_av_start_stream(c);
                    }
                }
            }
            hal_bt_a2dp_try_enable_and_trigger();
        } else if (info->profile_role == AV_AUDIO_SNK) {
            SV_LOG_INFO("[HAL_BT] A2DP sink(phone) connected");
            memcpy(s_bt_role_dev[SV_BT_ROLE_PHONE].addr, info->mac.addr, 6);
            s_bt_role_dev[SV_BT_ROLE_PHONE].in_use = 1;
            hal_bt_a2dp_try_enable_and_trigger();
        }
        break;
    }

    /* A2DP profile 断开 */
    case BT_NOTIFY_A2DP_PROFILE_DISCONNECTED:
    {
        bt_notify_profile_state_info_t *info = (bt_notify_profile_state_info_t *)data;
        if (info == NULL) break;
        bts2s_av_inst_data *inst = bt_av_get_inst_data();
        if (info->profile_role == AV_AUDIO_SRC) {
            SV_LOG_INFO("[HAL_BT] A2DP source(phone) disconnected");
            if (bt_av_get_src_streaming_number() == 0) {
                rt_ringbuffer32_reset(&s_hal_a2dp_relay.rb);
            }
        } else if (info->profile_role == AV_AUDIO_SNK) {
            SV_LOG_INFO("[HAL_BT] A2DP sink(earphone) disconnected");
            uint8_t c;
            for (c = 0; c < MAX_CONNS; c++) {
                if (inst->con[c].st == avconned_streaming &&
                    inst->con[c].cfg == AV_AUDIO_SRC) {
                    bt_av_suspend_stream(c);
                }
            }
        }
        break;
    }

    /* A2DP 开始推流 */
    case BT_NOTIFY_A2DP_START_IND:
    {
        if (s_hal_a2dp_relay.enabled) {
            bts2s_av_inst_data *inst = bt_av_get_inst_data();
            uint8_t c;
            for (c = 0; c < MAX_CONNS; c++) {
                if (inst->con[c].st == avconned_open && inst->con[c].cfg == AV_AUDIO_SRC) {
                    if (bt_av_get_src_streaming_number() == 0)
                        s_hal_a2dp_relay.need_trigger = 1;
                    bt_av_start_stream(c);
                }
            }
        }
        break;
    }

    /* A2DP 暂停推流 */
    case BT_NOTIFY_A2DP_SUSPEND_IND:
    {
        bts2s_av_inst_data *inst = bt_av_get_inst_data();
        uint8_t c;
        for (c = 0; c < MAX_CONNS; c++) {
            if (inst->con[c].st == avconned_streaming &&
                inst->con[c].cfg == AV_AUDIO_SRC) {
                bt_av_suspend_stream(c);
                break;
            }
        }
        break;
    }

    /* A2DP 音频数据到达: 写入环形缓冲, 达阈值启动 bt_avsrc_sharing */
    case BT_NOTIFY_A2DP_DATA_IND:
    {
        bt_notify_a2dp_data_t *media = (bt_notify_a2dp_data_t *)data;
        if (media == NULL) break;
        if (bt_av_get_src_streaming_number() > 0 && s_hal_a2dp_relay.enabled) {
            if (s_hal_a2dp_relay.need_trigger == 1 &&
                rt_ringbuffer32_data_len(&s_hal_a2dp_relay.rb) >= AV_MTU_SIZE * SINK_DATA_LIST_START_THRESHOLD &&
                (bt_av_get_src_streaming_number() == bt_av_get_src_connected_number())) {
                s_hal_a2dp_relay.need_trigger = 0;
                SV_LOG_INFO("[HAL_BT] A2DP relay data start...");
                bt_avsrc_sharing(&s_hal_a2dp_relay.rb);
            }
            if (rt_ringbuffer32_space_len(&s_hal_a2dp_relay.rb) < media->data_length + 2) {
                SV_LOG_INFO("[HAL_BT] A2DP relay buffer overflow");
            } else {
                uint16_t pkt_len = media->data_length;
                rt_ringbuffer32_put(&s_hal_a2dp_relay.rb, (uint8_t *)&pkt_len, sizeof(pkt_len));
                rt_size_t len = rt_ringbuffer32_put(&s_hal_a2dp_relay.rb, media->data, media->data_length);
                if (len != media->data_length) {
                    SV_LOG_INFO("[HAL_BT] A2DP relay ringbuffer error...");
                }
            }
        } else {
            static uint16_t dbg = 0;
            if (dbg++ % 2000 == 0)
                SV_LOG_INFO("[HAL_BT] A2DP relay wait start (enabled=%u)", (unsigned int)s_hal_a2dp_relay.enabled);
        }
        bfree(media->data);
        break;
    }

    default:
        break;
    }
}

static int hal_bt_interface_event_handler(uint16_t type, uint16_t event_id,
                                         uint8_t *data, uint16_t data_len)
{
    sv_int32_t need_callback = 0;

    /* AVRCP 媒体事件单独分发, 与 BT_NOTIFY_COMMON 解耦 */
    if (type == BT_NOTIFY_AVRCP)
    {
        need_callback = hal_bt_avrcp_event_handler(event_id, data, data_len);
    }
    /* PBAP 电话本/通话记录事件分发 */
    else if (type == BT_NOTIFY_PBAP)
    {
        need_callback = hal_bt_pbap_event_handler(event_id, data, data_len);
    }
    /* HFP HF 事件 (手机侧通话) */
    else if (type == BT_NOTIFY_HFP_HF)
    {
        hal_bt_hfp_relay_handle_hf_event(event_id, data);
    }
    /* HFP AG 事件 (耳机侧通话) */
    else if (type == BT_NOTIFY_HFP_AG)
    {
        hal_bt_hfp_relay_handle_ag_event(event_id, data);
    }
    /* COMMON 通用事件分发 (含 SCO) */
    else if (type == BT_NOTIFY_COMMON)
    {
        /* SCO 连接: 对讲态走 intercom, 否则走手机转发 */
        if (event_id == BT_NOTIFY_COMMON_SCO_CONNECTED)
        {
            bt_notify_device_sco_info_t *sco = (bt_notify_device_sco_info_t *)data;
            if (s_intercom.state == HAL_BT_INTERCOM_ACTIVE)
            {
                hal_bt_intercom_handle_sco(event_id, sco);
            }
            else
            {
                hal_bt_hfp_relay_handle_sco(event_id, sco);
            }
        }
        /* SCO 断开: 对讲态走 intercom, 否则走手机转发, 通话结束后恢复 A2DP */
        else if (event_id == BT_NOTIFY_COMMON_SCO_DISCONNECTED)
        {
            bt_notify_device_sco_info_t *sco = (bt_notify_device_sco_info_t *)data;
            if (s_intercom.state == HAL_BT_INTERCOM_ACTIVE)
            {
                hal_bt_intercom_handle_sco(event_id, sco);
            }
            else
            {
                hal_bt_hfp_relay_handle_sco(event_id, sco);
                /* 通话 SCO 断开后恢复 A2DP 推流 */
                if (sco->sco_type == BT_NOTIFY_HFP_HF)
                {
                    hal_bt_a2dp_resume_stream();
                }
            }
        }
        else
        {
            need_callback = hal_bt_common_event_handler(event_id, data, data_len);
        }
    }
    /* A2DP 音乐转发事件分发 (手机↔耳机中继) */
    else if (type == BT_NOTIFY_A2DP)
    {
        hal_bt_a2dp_event_handler(event_id, data, data_len);
    }

    /* 统一回调: 子 handler 返回 1 表示已填充 s_bt_evt, 需要上送 */
    if (need_callback && s_hal_bt_callback != SV_NULL)
    {
        s_hal_bt_callback(&s_bt_evt);
    }

    return 0;
}

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 初始化蓝牙硬件抽象层
 *
 * @details 注册蓝牙事件通知回调, 启用 SiFli 原厂 BLE 控制器, 完成蓝牙事件模块的初始化。
 *          当前为桩实现, 恒返回 SV_BT_ERROR。
 *
 * @param[in]     cfg     蓝牙 HAL 配置指针 (当前未使用)
 *
 * @return 初始化结果
 * @retval SV_BT_OK 初始化成功
 */
sv_bluetooth_err_t hal_bluetooth_init(const sv_hal_bluetooth_config_t *cfg)
{
    (void)cfg;
    /* 先注册回调, 保证不漏掉 READY 事件。
     * 事件通道保留 bt_interface 通知机制(而非改走 RT 事件), 原因:
     *   1) A2DP 流数据(BT_NOTIFY_A2DP_DATA_IND)在 RT 事件层被 CFG_AV_TRANSFOR 屏蔽
     *      (该宏全 SDK 无定义), 改走 RT 会拿不到音乐中继所需音频数据;
     *   2) RT 的 BT_EVENT_CONNECT_COMPLETE 不带 res/profile_role, 无法区分 A2DP
     *      SRC(耳机)/SNK(手机), 会破坏中继使能判断。
     * 因此本层只把"命令下发"适配到 RT 设备。 */
    bt_interface_register_bt_event_notify_callback(hal_bt_interface_event_handler);

    /* 获取 RT 蓝牙设备句柄(协议栈已在组件初始化阶段注册), 命令统一经 rt_device_control() 下发 */
    s_bt_dev = rt_device_find(BT_DEVICE_NAME);
    if (s_bt_dev == SV_NULL)
    {
        SV_LOG_INFO("[HAL_BT] rt device \"%s\" not found!", BT_DEVICE_NAME);
    }
    else
    {
        SV_LOG_INFO("[HAL_BT] rt device \"%s\" found", BT_DEVICE_NAME);
    }

    rt_ringbuffer32_init(&s_hal_a2dp_relay.rb, s_hal_a2dp_relay.rb_buf, HAL_A2DP_RB_SIZE);

    sifli_ble_enable();   /* SiFli 原厂 BLE 控制器启用 */

    /* 创建 BLE 上电初始化线程(信号量 + 线程): BLE 上电事件在协议栈任务上下文里派发,
       而"注册GATT服务/起广播"是同步等协议栈回执的调用, 必须在独立线程中执行,
       否则会在事件回调里自等 → 死锁(详见 hal_bt_ble_poweron_thread 注释) */
    if (s_hal_bt_ble_pwr_thread.handle == SV_OS_NULL) {
        sv_sem_cfg_t sem_cfg = {
            .name          = "bt_ble_pwr",
            .initial_count = 0U,
        };
        sv_thread_cfg_t thread_cfg = {
            .name       = "bt_ble_pwr",
            .entry      = hal_bt_ble_poweron_thread,
            .arg        = SV_NULL,
            .stack_size = HAL_BT_BLE_PWR_THREAD_STACK_SIZE,
            .priority   = HAL_BT_BLE_PWR_THREAD_PRIORITY,
        };

        s_hal_bt_ble_pwr_sem    = sv_sem_create(&sem_cfg);
        s_hal_bt_ble_pwr_thread = sv_thread_create(&thread_cfg);

        if ((s_hal_bt_ble_pwr_sem.handle == SV_OS_NULL) ||
            (s_hal_bt_ble_pwr_thread.handle == SV_OS_NULL)) {
            SV_LOG_INFO("[HAL_BT] create BLE poweron task FAILED (sem=%p thread=%p)",
                        s_hal_bt_ble_pwr_sem.handle, s_hal_bt_ble_pwr_thread.handle);
        } else {
            (void)sv_thread_startup(s_hal_bt_ble_pwr_thread);
            SV_LOG_INFO("[HAL_BT] BLE poweron task created (stack=%u prio=%u)",
                        (unsigned int)HAL_BT_BLE_PWR_THREAD_STACK_SIZE,
                        (unsigned int)HAL_BT_BLE_PWR_THREAD_PRIORITY);
        }
    }

    SV_LOG_INFO("BT event module initialized (BT stack on HCPU, no IPC)");
    return SV_BT_OK;
}

/**
 * @brief 去初始化蓝牙硬件抽象层
 *
 * @details 释放蓝牙硬件抽象层资源。
 *
 * @return 去初始化结果
 * @retval SV_BT_OK 去初始化成功
 */
sv_bluetooth_err_t hal_bluetooth_deinit(void)
{
    return SV_BT_OK;
}

/**
 * @brief 通过蓝牙写入数据 (CHIP模式下: 解析命令并直接驱动BT协议栈)
 *
 * @details 数据格式:
 *            - data[0]                     = sv_bluetooth_cmd_type_t (命令类型)
 *            - data[1 .. len-1]            = 命令参数 (若 len==1 则无参数)
 *
 *          各命令对应的底层调用参见 app_bt_event.c 中 Shell 命令映射表。
 *          蓝牙命令统一经 rt_device_control() 下发到 RT 设备 "bt_device"。
 *
 * @param[in]     data   待写入数据指针 (格式见上述)
 * @param[in]     len    待写入数据长度 (字节, 至少为 1)
 *
 * @return 写入结果
 * @retval SV_BT_OK          命令已下发
 * @retval SV_BT_ERROR_PARAM 参数无效(data==NULL 或 len<1 或未知命令)
 * @retval SV_BT_ERROR       RT 蓝牙设备未注册, 或媒体控制等命令无可用连接设备
 */
sv_int32_t hal_bluetooth_write(const sv_uint8_t *data, sv_uint32_t len)
{
    SV_LOG_INFO("[HAL_BT] write: event  is  trip!");
    if (s_bt_dev == SV_NULL)   /* RT 蓝牙设备未注册时直接返回, 避免向空句柄下发命令 */
    {
        SV_LOG_INFO("[HAL_BT] write ignored: rt bt device not found");
        return (sv_int32_t)SV_BT_ERROR;
    }
    if (data == SV_NULL || len < 1U)
    {
        SV_LOG_INFO("BT WRITE ignored: data=%p len=%u", (void *)data, (unsigned int)len);
        return (sv_int32_t)SV_BT_ERROR_PARAM;
    }
    sv_bluetooth_cmd_type_t cmd       = (sv_bluetooth_cmd_type_t)data[0];
    const sv_uint8_t       *params    = (len > 1U) ? &data[1] : SV_NULL;
    sv_uint32_t             params_len = (len > 1U) ? (len - 1U) : 0U;

    switch (cmd)
    {
    /* 查询版本号 */
    case SV_BT_CMD_QUERY_VERSION:
        SV_LOG_INFO("[HAL_BT] write: QUERY_VERSION");
        break;

    /* 设置设备名称 */
    case SV_BT_CMD_SET_NAME:
        SV_LOG_INFO("[HAL_BT] write: SET_NAME");
        break;

    case SV_BT_CMD_QUERY_MAC_BT:
    {
        bt_mac_t  mac = {0};
        sv_uint8_t i;

        SV_LOG_INFO("[HAL_BT] write: QUERY_MAC");
        /* BT_CONTROL_GET_BT_MAC 同步返回本机 MAC 且不产生事件, 故在此直接上送 MAC 事件 */
        if ((bt_err_t)rt_device_control(s_bt_dev, BT_CONTROL_GET_BT_MAC, &mac) == BT_EOK)
        {
            (void)memset(&s_bt_evt, 0, sizeof(s_bt_evt));
            s_bt_evt.event = SV_BT_EVENT_LOCAL_MAC;
            /* mac.addr 为小端(addr[0]=地址最低字节), 转成标准显示顺序(高位在前) */
            for (i = 0U; i < 6U; i++)
            {
                s_bt_evt.data.local_mac.mac[i] = mac.addr[5U - i];
            }
            s_bt_evt.data.local_mac.is_valid = 1;
            if (s_hal_bt_callback != SV_NULL)
            {
                s_hal_bt_callback(&s_bt_evt);
            }
        }
        else
        {
            SV_LOG_INFO("[HAL_BT] QUERY_MAC failed");
        }
        break;
    }

    /* 开始扫描 (兼容旧接口) */
    case SV_BT_CMD_START_SCAN:
        SV_LOG_INFO("[HAL_BT] write: START_SCAN (legacy)");
        {
            bt_start_inquiry_ex_t para = {0};
            para.max_rsp      = 10U;    /* 最多上报 10 个设备 */
            para.max_timeout  = 30U;    /* 搜索最长 30 秒 */
            para.dev_cls_mask = 0U;     /* 0 = 不限设备类别 */
            (void)rt_device_control(s_bt_dev, BT_CONTROL_SEARCH_EQUIPMENT_EX, &para);
        }
        break;

    /* 停止扫描 */
    case SV_BT_CMD_STOP_SCAN:
        SV_LOG_INFO("[HAL_BT] write: STOP_SCAN");
        (void)rt_device_control(s_bt_dev, BT_CONTROL_CANCEL_SEARCH, SV_NULL);
        break;

    /* 发送数据 */
    case SV_BT_CMD_SEND_DATA:
        SV_LOG_INFO("[HAL_BT] write: SEND_DATA len=%u", (unsigned int)params_len);
        break;

    /* 软复位 */
    case SV_BT_CMD_SOFT_RESET:
        SV_LOG_INFO("[HAL_BT] write: SOFT_RESET");
        break;

    /* 查询低功耗蓝牙MAC */
    case SV_BT_CMD_QUERY_MAC_BLE:
        SV_LOG_INFO("[HAL_BT] write: QUERY_MAC_BLE");
        break;

    /* 查询经典蓝牙名称 */
    case SV_BT_CMD_QUERY_NAME_BT:
        SV_LOG_INFO("[HAL_BT] write: QUERY_NAME_BT");
        (void)rt_device_control(s_bt_dev, BT_CONTROL_RD_LOCAL_NAME, SV_NULL);
        break;

    /* 查询低功耗蓝牙名称 */
    case SV_BT_CMD_QUERY_NAME_BLE:
        SV_LOG_INFO("[HAL_BT] write: QUERY_NAME_BLE");
        break;

    /* 启动经典蓝牙扫描 */
    case SV_BT_CMD_START_SCAN_BT:
    {
        bt_start_inquiry_ex_t para = {0};
        SV_LOG_INFO("[HAL_BT] write: START_SCAN_BT");
        para.max_rsp      = 10U;    /* 最多上报 10 个设备 */
        para.max_timeout  = 30U;    /* 搜索最长 30 秒 */
        para.dev_cls_mask = 0U;     /* 0 = 不限设备类别 */
        (void)rt_device_control(s_bt_dev, BT_CONTROL_SEARCH_EQUIPMENT_EX, &para);
        break;
    }

    /* 启动低功耗蓝牙扫描 */
    case SV_BT_CMD_START_SCAN_BLE:
        SV_LOG_INFO("[HAL_BT] write: START_SCAN_BLE");
        break;

    /* 连接手机 (板子作Sink/HF, data[1..6]=MAC)
     * 保持 bt_interface 直调: 板子作 HF/Sink 还是 AG/Source 由应用层按角色显式指定,
     * RT 的 BT_CONTROL_CONNECT_DEVICE_EX 依赖配对表/内部 role 推断, 无法表达该语义 */
    case SV_BT_CMD_CONNECT_PHONE:
        if (params != SV_NULL && params_len >= 6) {
            SV_LOG_INFO("[HAL_BT] write: CONNECT_PHONE mac=%s", (const char *)params);
        }
        if (params != SV_NULL && params_len >= 6)
        {
            sv_bt_set_role_mac(SV_BT_ROLE_PHONE, (const sv_uint8_t *)params);
            bt_interface_conn_ext((unsigned char *)params, BT_PROFILE_HFP);
            bt_interface_conn_ext((unsigned char *)params, BT_PROFILE_A2DP);
            bt_interface_conn_ext((unsigned char *)params, BT_PROFILE_AVRCP);
        }
        break;

    /* 连接耳机1 (板子作Source/AG, data[1..6]=MAC) */
    case SV_BT_CMD_CONNECT_EARPHONE1:
        if (params != SV_NULL && params_len >= 6) {
            SV_LOG_INFO("[HAL_BT] write: CONNECT_EARPHONE1 mac=%s", (const char *)params);
        }
        if (params != SV_NULL && params_len >= 6)
        {
            sv_bt_set_role_mac(SV_BT_ROLE_EAR1, (const sv_uint8_t *)params);
            bt_interface_conn_to_source_ext((unsigned char *)params, BT_PROFILE_HFP);
            bt_interface_conn_to_source_ext((unsigned char *)params, BT_PROFILE_A2DP);
            bt_interface_conn_to_source_ext((unsigned char *)params, BT_PROFILE_AVRCP);
        }
        break;

    /* 连接耳机2 (板子作Source/AG, data[1..6]=MAC) */
    case SV_BT_CMD_CONNECT_EARPHONE2:
        if (params != SV_NULL && params_len >= 6) {
            SV_LOG_INFO("[HAL_BT] write: CONNECT_EARPHONE2 mac=%s", (const char *)params);
        }
        if (params != SV_NULL && params_len >= 6)
        {
            sv_bt_set_role_mac(SV_BT_ROLE_EAR2, (const sv_uint8_t *)params);
            bt_interface_conn_to_source_ext((unsigned char *)params, BT_PROFILE_HFP);
            bt_interface_conn_to_source_ext((unsigned char *)params, BT_PROFILE_A2DP);
            bt_interface_conn_to_source_ext((unsigned char *)params, BT_PROFILE_AVRCP);
        }
        break;

    /* 断开手机
     * 保持 bt_interface 直调: RT 的 BT_CONTROL_DISCONNECT_PROFILE 以 conn_idx 定位且
     * 仅断开单条 profile, 而这里需按 MAC 一次性断开 HFP/A2DP/AVRCP 三条 profile */
    case SV_BT_CMD_DISCONNECT_PHONE:
    {
        SV_LOG_INFO("[HAL_BT] write: DISCONNECT_PHONE");
        sv_uint8_t mac[6];
        if (!sv_bt_get_role_mac(SV_BT_ROLE_PHONE, mac))
        {
            SV_LOG_INFO("[HAL_BT] DISCONNECT_PHONE failed: no phone role set");
            break;
        }
        bt_interface_disc_ext((unsigned char *)mac, BT_PROFILE_HFP);
        bt_interface_disc_ext((unsigned char *)mac, BT_PROFILE_A2DP);
        bt_interface_disc_ext((unsigned char *)mac, BT_PROFILE_AVRCP);
        break;
    }

    /* 断开耳机1 */
    case SV_BT_CMD_DISCONNECT_EARPHONE1:
    {
        SV_LOG_INFO("[HAL_BT] write: DISCONNECT_EARPHONE1");
        sv_uint8_t mac[6];
        if (!sv_bt_get_role_mac(SV_BT_ROLE_EAR1, mac))
        {
            SV_LOG_INFO("[HAL_BT] DISCONNECT_EARPHONE1 failed: no ear1 role set");
            break;
        }
        bt_interface_disc_ext((unsigned char *)mac, BT_PROFILE_HFP);
        bt_interface_disc_ext((unsigned char *)mac, BT_PROFILE_A2DP);
        bt_interface_disc_ext((unsigned char *)mac, BT_PROFILE_AVRCP);
        break;
    }

    /* 断开耳机2 */
    case SV_BT_CMD_DISCONNECT_EARPHONE2:
    {
        SV_LOG_INFO("[HAL_BT] write: DISCONNECT_EARPHONE2");
        sv_uint8_t mac[6];
        if (!sv_bt_get_role_mac(SV_BT_ROLE_EAR2, mac))
        {
            SV_LOG_INFO("[HAL_BT] DISCONNECT_EARPHONE2 failed: no ear2 role set");
            break;
        }
        bt_interface_disc_ext((unsigned char *)mac, BT_PROFILE_HFP);
        bt_interface_disc_ext((unsigned char *)mac, BT_PROFILE_A2DP);
        bt_interface_disc_ext((unsigned char *)mac, BT_PROFILE_AVRCP);
        break;
    }

    /* 查询经典蓝牙配对信息 (逐条回调, Server层累积)
     * 保持 bt_cm_get_bonded_dev() 直调: bt_device 未提供配对表读取命令 */
    case SV_BT_CMD_QUERY_BT_PAIR:
    {
        SV_LOG_INFO("[HAL_BT] write: QUERY_BT_PAIR");
        bt_cm_bonded_dev_t *bonded = bt_cm_get_bonded_dev();
        if (bonded == NULL)
        {
            SV_LOG_INFO("[HAL_BT] QUERY_BT_PAIR: no bonded table");
            break;
        }
        sv_uint32_t i;
        sv_uint32_t cnt = 0;
        for (i = 0; i < BT_CM_MAX_BOND; i++)
        {
            if (bonded->info[i].is_use == 0) continue;
            if (cnt >= SV_BT_PAIRED_DEV_MAX) break;
            sv_uint8_t mac[6];
            bt_addr_convert(&bonded->info[i].bd_addr, mac);
            (void)memset(&s_bt_evt, 0, sizeof(s_bt_evt));
            s_bt_evt.event = SV_BT_EVENT_QUERY_PAIR;
            (void)snprintf((char *)s_bt_evt.data.pair_list.mac,
                           COMMON_BT_MAC_STR_LEN,
                           "%02X:%02X:%02X:%02X:%02X:%02X",
                           mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
            /* bt_cm_bonded_dev_t 无 name 字段, 用设备类型+MAC后6位作为显示名称 */
            (void)snprintf((char *)s_bt_evt.data.pair_list.name,
                           COMMON_BT_NAME_MAX_LEN, "%s:%02X%02X%02X",
                           (bonded->info[i].link_type == BT_LINK_PHONE) ? "Phone" : "Ear",
                           mac[3], mac[4], mac[5]);
            s_bt_evt.data.pair_list.is_valid = 1;
            if (s_hal_bt_callback != SV_NULL)
            {
                s_hal_bt_callback(&s_bt_evt);
            }
            cnt++;
        }
        SV_LOG_INFO("[HAL_BT] QUERY_BT_PAIR: count=%u", (unsigned int)cnt);
        break;
    }

    /* 清除经典蓝牙配对信息 (含本地状态清理) */
    case SV_BT_CMD_CLEAR_BT_PAIR:
    {
        SV_LOG_INFO("[HAL_BT] write: CLEAR_BT_PAIR");
        sv_uint32_t i;
        /* 先断开所有已连接设备的 profile */
        for (i = 0; i < SV_BT_ROLE_NUM; i++)
        {
            if (s_bt_role_dev[i].in_use)
            {
                bt_interface_disc_ext((unsigned char *)s_bt_role_dev[i].addr, BT_PROFILE_HFP);
                bt_interface_disc_ext((unsigned char *)s_bt_role_dev[i].addr, BT_PROFILE_A2DP);
                bt_interface_disc_ext((unsigned char *)s_bt_role_dev[i].addr, BT_PROFILE_AVRCP);
            }
        }
        /* 清除配对表 */
        bt_cm_delete_bonded_devs();
        /* 清理角色槽 */
        for (i = 0; i < SV_BT_ROLE_NUM; i++)
        {
            s_bt_role_dev[i].in_use = 0;
            (void)memset(s_bt_role_dev[i].addr, 0, 6);
        }
        break;
    }

    /* 对讲控制: 启动
     * 保持 bt_hfp_connect_audio() 直调: RT 的 BT_CONTROL_AUDIO_TRANSFER_EX 先在配对表里
     * 查 link_type 且未判空即取用, 耳机不在配对表时会空指针; 这里按已记录 MAC 直连 SCO 更可靠 */
    case SV_BT_CMD_INTERCOM_START:
    {
        SV_LOG_INFO("[HAL_BT] write: INTERCOM_START");
        if (s_bt_role_dev[SV_BT_ROLE_EAR1].in_use == 0 ||
            s_bt_role_dev[SV_BT_ROLE_EAR2].in_use == 0)
        {
            SV_LOG_INFO("[HAL_BT] INTERCOM: need both ear1 & ear2 connected");
            break;
        }
        BTS2S_BD_ADDR a1, a2;
        memcpy(s_intercom.ear1_mac, s_bt_role_dev[SV_BT_ROLE_EAR1].addr, 6);
        memcpy(s_intercom.ear2_mac, s_bt_role_dev[SV_BT_ROLE_EAR2].addr, 6);
        s_intercom.state = HAL_BT_INTERCOM_ACTIVE;
        bt_addr_convert_to_bts((bd_addr_t *)s_intercom.ear1_mac, &a1);
        bt_addr_convert_to_bts((bd_addr_t *)s_intercom.ear2_mac, &a2);
        bt_hfp_connect_audio(&a1);
        bt_hfp_connect_audio(&a2);
        SV_LOG_INFO("[HAL_BT] INTERCOM: started (ear1 & ear2 SCO)");
        break;
    }

    /* 对讲控制: 停止 */
    case SV_BT_CMD_INTERCOM_STOP:
    {
        SV_LOG_INFO("[HAL_BT] write: INTERCOM_STOP");
        BTS2S_BD_ADDR a1, a2;
        bt_addr_convert_to_bts((bd_addr_t *)s_intercom.ear1_mac, &a1);
        bt_addr_convert_to_bts((bd_addr_t *)s_intercom.ear2_mac, &a2);
        bt_hfp_disconnect_audio(&a1);
        bt_hfp_disconnect_audio(&a2);
        s_intercom.state        = HAL_BT_INTERCOM_IDLE;
        s_intercom.sco_up_count = 0;
        SV_LOG_INFO("[HAL_BT] INTERCOM: stopped");
        break;
    }

    /* HFP 拨号 (通过手机) */
    case SV_BT_CMD_HFP_DIAL:
    {
        if (params != SV_NULL && params_len > 0U) {
            phone_number_t num = {0};
            sv_uint32_t    copy_len = params_len;   /* 实际写入 bt_device 号码缓冲区的长度 */

            SV_LOG_INFO("[HAL_BT] write: HFP_DIAL number=%s", (const char *)params);
            if (copy_len > (sv_uint32_t)sizeof(num.number))   /* 超出 BT_MAX_PHONE_NUMBER_LEN 则截断 */
            {
                copy_len = (sv_uint32_t)sizeof(num.number);
            }
            memcpy(num.number, params, copy_len);
            num.size = (int)copy_len;
            (void)rt_device_control(s_bt_dev, BT_CONTROL_MAKE_CALL, &num);
        } else {
            SV_LOG_INFO("[HAL_BT] HFP_DIAL failed: no number");
        }
        break;
    }

    /* 媒体控制: 上一曲 */
    case SV_BT_CMD_MEDIA_PREV:
    {
        SV_LOG_INFO("[HAL_BT] write: MEDIA_PREV");
        bt_notify_device_mac_t mac;
        sv_uint8_t phone_mac[6];    /* 手机角色已记录的 MAC */
        if (!sv_bt_get_role_mac(SV_BT_ROLE_PHONE, phone_mac))
        {
            SV_LOG_INFO("[HAL_BT] MEDIA_PREV failed: no phone connected");
            break;
        }
        memcpy(mac.addr, phone_mac, 6);
        (void)rt_device_control(s_bt_dev, BT_CONTROL_AVRCP_PREVIOUS, &mac);
        break;
    }

    /* 媒体控制: 下一曲 */
    case SV_BT_CMD_MEDIA_NEXT:
    {
        SV_LOG_INFO("[HAL_BT] write: MEDIA_NEXT");
        bt_notify_device_mac_t mac;
        sv_uint8_t phone_mac[6];    /* 手机角色已记录的 MAC */
        if (!sv_bt_get_role_mac(SV_BT_ROLE_PHONE, phone_mac))
        {
            SV_LOG_INFO("[HAL_BT] MEDIA_NEXT failed: no phone connected");
            break;
        }
        memcpy(mac.addr, phone_mac, 6);
        (void)rt_device_control(s_bt_dev, BT_CONTROL_AVRCP_NEXT, &mac);
        break;
    }

    /* 媒体控制: 播放 */
    case SV_BT_CMD_MEDIA_PLAY:
    {
        SV_LOG_INFO("[HAL_BT] write: MEDIA_PLAY");
        bt_notify_device_mac_t mac;
        sv_uint8_t phone_mac[6];    /* 手机角色已记录的 MAC */
        if (!sv_bt_get_role_mac(SV_BT_ROLE_PHONE, phone_mac))
        {
            SV_LOG_INFO("[HAL_BT] MEDIA_PLAY failed: no phone connected");
            break;
        }
        memcpy(mac.addr, phone_mac, 6);
        (void)rt_device_control(s_bt_dev, BT_CONTROL_AVRCP_PLAY, &mac);
        break;
    }

    /* 媒体控制: 暂停 */
    case SV_BT_CMD_MEDIA_PAUSE:
    {
        SV_LOG_INFO("[HAL_BT] write: MEDIA_PAUSE");
        bt_notify_device_mac_t mac;
        sv_uint8_t phone_mac[6];    /* 手机角色已记录的 MAC */
        if (!sv_bt_get_role_mac(SV_BT_ROLE_PHONE, phone_mac))
        {
            SV_LOG_INFO("[HAL_BT] MEDIA_PAUSE failed: no phone connected");
            break;
        }
        memcpy(mac.addr, phone_mac, 6);
        (void)rt_device_control(s_bt_dev, BT_CONTROL_AVRCP_PAUSE, &mac);
        break;
    }

    /* 电话控制: 拨号 */
    case SV_BT_CMD_PHONE_DIAL:
        SV_LOG_INFO("[HAL_BT] write: PHONE_DIAL");
        break;

    /* 电话控制: 接听 */
    case SV_BT_CMD_PHONE_ANSWER:
        SV_LOG_INFO("[HAL_BT] write: PHONE_ANSWER");
        break;

    /* 通讯录访问 (PBAP)
     * set_pb 走 rt_device_control(BT_CONTROL_PBAP_SET_PB);
     * connect_request 保持 bt_interface 直调: bt_device 未提供 PBAP 连接命令
     * 注: pbap_public.h 的 BTS2E_PBAP_* 与 bt_device.h 的 pbap_*_t 取值顺序一致, 可直接强转 */
    case SV_BT_CMD_PBAP_ACCESS:
    {
        SV_LOG_INFO("[HAL_BT] write: PBAP_ACCESS, connected=%u", (unsigned int)s_hal_bt_pbap.connected);
        sv_uint8_t phone_mac[6];
        BTS2S_BD_ADDR bd;
        if (!sv_bt_get_role_mac(SV_BT_ROLE_PHONE, phone_mac))
        {
            SV_LOG_INFO("[HAL_BT] PBAP_ACCESS failed: no phone connected");
            break;
        }
        if (s_hal_bt_pbap.connected) {
            /* 已连接, 直接发 set_pb */
            SV_LOG_INFO("[HAL_BT] PBAP already connected, set_pb directly");
            s_hal_bt_pbap.pending_repos     = (sv_uint8_t)PBAP_LOCAL;
            s_hal_bt_pbap.pending_phonebook = PBAP_PB;
            s_hal_bt_pbap.state = SV_BT_PBAP_ST_SET_PATH;

            bt_pbap_pb_set_t set;   /* PBAP 设置电话本路径参数: 仓库 / 电话本对象 */

            set.repos      = (pbap_phone_repository_t)PBAP_LOCAL;
            set.phone_book = (pbap_phone_book_t)PBAP_PB;
            (void)rt_device_control(s_bt_dev, BT_CONTROL_PBAP_SET_PB, &set);
        } else {
            /* 未连接, 先 connect, 等 CONNECTED 回调中自动 set_pb */
            s_hal_bt_pbap.pending_repos     = (sv_uint8_t)PBAP_LOCAL;
            s_hal_bt_pbap.pending_phonebook = PBAP_PB;
            s_hal_bt_pbap.pending_request   = 1;
            bt_addr_convert_to_bts((bd_addr_t *)phone_mac, &bd);
            SV_LOG_INFO("[HAL_BT] PBAP CONNECT: %02X:%02X:%02X:%02X:%02X:%02X",
                        phone_mac[0], phone_mac[1], phone_mac[2], phone_mac[3], phone_mac[4], phone_mac[5]);
            bt_pbap_client_connect_request(&bd, FALSE);
        }
        break;
    }

    /* 停止通讯录上报 (仅清空状态, 不断开 PBAP 连接) */
    case SV_BT_CMD_PBAP_DISCONNECT:
    {
        SV_LOG_INFO("[HAL_BT] write: PBAP_DISCONNECT (keep pbap connected)");
        s_hal_bt_pbap.state = SV_BT_PBAP_ST_CONNECTED;
        s_hal_bt_pbap.pending_request = 0;
        break;
    }

    /* 未接电话查询 (PBAP_MCH) */
    case SV_BT_CMD_QUERY_MISSED_CALL:
    {
        SV_LOG_INFO("[HAL_BT] write: QUERY_MISSED_CALL, connected=%u", (unsigned int)s_hal_bt_pbap.connected);
        sv_uint8_t phone_mac[6];
        BTS2S_BD_ADDR bd;
        if (!sv_bt_get_role_mac(SV_BT_ROLE_PHONE, phone_mac)) {
            SV_LOG_INFO("[HAL_BT] QUERY_MISSED_CALL failed: no phone connected");
            break;
        }
        if (s_hal_bt_pbap.connected) {
            SV_LOG_INFO("[HAL_BT] PBAP already connected, set_pb directly");
            s_hal_bt_pbap.pending_repos     = (sv_uint8_t)PBAP_LOCAL;
            s_hal_bt_pbap.pending_phonebook = PBAP_MCH;
            s_hal_bt_pbap.state = SV_BT_PBAP_ST_SET_PATH;

            bt_pbap_pb_set_t set;   /* PBAP 设置电话本路径参数: 仓库 / 电话本对象 */

            set.repos      = (pbap_phone_repository_t)PBAP_LOCAL;
            set.phone_book = (pbap_phone_book_t)PBAP_MCH;
            (void)rt_device_control(s_bt_dev, BT_CONTROL_PBAP_SET_PB, &set);
        } else {
            s_hal_bt_pbap.pending_repos     = (sv_uint8_t)PBAP_LOCAL;
            s_hal_bt_pbap.pending_phonebook = PBAP_MCH;
            s_hal_bt_pbap.pending_request   = 1;
            bt_addr_convert_to_bts((bd_addr_t *)phone_mac, &bd);
            SV_LOG_INFO("[HAL_BT] PBAP CONNECT: %02X:%02X:%02X:%02X:%02X:%02X",
                        phone_mac[0], phone_mac[1], phone_mac[2], phone_mac[3], phone_mac[4], phone_mac[5]);
            bt_pbap_client_connect_request(&bd, FALSE);
        }
        break;
    }

    /* 已接电话查询 (PBAP_ICH) */
    case SV_BT_CMD_QUERY_ANSWERED_CALL:
    {
        SV_LOG_INFO("[HAL_BT] write: QUERY_ANSWERED_CALL, connected=%u", (unsigned int)s_hal_bt_pbap.connected);
        sv_uint8_t phone_mac[6];
        BTS2S_BD_ADDR bd;
        if (!sv_bt_get_role_mac(SV_BT_ROLE_PHONE, phone_mac)) {
            SV_LOG_INFO("[HAL_BT] QUERY_ANSWERED_CALL failed: no phone connected");
            break;
        }
        if (s_hal_bt_pbap.connected) {
            SV_LOG_INFO("[HAL_BT] PBAP already connected, set_pb directly");
            s_hal_bt_pbap.pending_repos     = (sv_uint8_t)PBAP_LOCAL;
            s_hal_bt_pbap.pending_phonebook = PBAP_ICH;
            s_hal_bt_pbap.state = SV_BT_PBAP_ST_SET_PATH;

            bt_pbap_pb_set_t set;   /* PBAP 设置电话本路径参数: 仓库 / 电话本对象 */

            set.repos      = (pbap_phone_repository_t)PBAP_LOCAL;
            set.phone_book = (pbap_phone_book_t)PBAP_ICH;
            (void)rt_device_control(s_bt_dev, BT_CONTROL_PBAP_SET_PB, &set);
        } else {
            s_hal_bt_pbap.pending_repos     = (sv_uint8_t)PBAP_LOCAL;
            s_hal_bt_pbap.pending_phonebook = PBAP_ICH;
            s_hal_bt_pbap.pending_request   = 1;
            bt_addr_convert_to_bts((bd_addr_t *)phone_mac, &bd);
            SV_LOG_INFO("[HAL_BT] PBAP CONNECT: %02X:%02X:%02X:%02X:%02X:%02X",
                        phone_mac[0], phone_mac[1], phone_mac[2], phone_mac[3], phone_mac[4], phone_mac[5]);
            bt_pbap_client_connect_request(&bd, FALSE);
        }
        break;
    }

    /* 已拨电话查询 (PBAP_OCH) */
    case SV_BT_CMD_QUERY_DIALED_CALL:
    {
        SV_LOG_INFO("[HAL_BT] write: QUERY_DIALED_CALL, connected=%u", (unsigned int)s_hal_bt_pbap.connected);
        sv_uint8_t phone_mac[6];
        BTS2S_BD_ADDR bd;
        if (!sv_bt_get_role_mac(SV_BT_ROLE_PHONE, phone_mac)) {
            SV_LOG_INFO("[HAL_BT] QUERY_DIALED_CALL failed: no phone connected");
            break;
        }
        if (s_hal_bt_pbap.connected) {
            SV_LOG_INFO("[HAL_BT] PBAP already connected, set_pb directly");
            s_hal_bt_pbap.pending_repos     = (sv_uint8_t)PBAP_LOCAL;
            s_hal_bt_pbap.pending_phonebook = PBAP_OCH;
            s_hal_bt_pbap.state = SV_BT_PBAP_ST_SET_PATH;

            bt_pbap_pb_set_t set;   /* PBAP 设置电话本路径参数: 仓库 / 电话本对象 */

            set.repos      = (pbap_phone_repository_t)PBAP_LOCAL;
            set.phone_book = (pbap_phone_book_t)PBAP_OCH;
            (void)rt_device_control(s_bt_dev, BT_CONTROL_PBAP_SET_PB, &set);
        } else {
            s_hal_bt_pbap.pending_repos     = (sv_uint8_t)PBAP_LOCAL;
            s_hal_bt_pbap.pending_phonebook = PBAP_OCH;
            s_hal_bt_pbap.pending_request   = 1;
            bt_addr_convert_to_bts((bd_addr_t *)phone_mac, &bd);
            SV_LOG_INFO("[HAL_BT] PBAP CONNECT: %02X:%02X:%02X:%02X:%02X:%02X",
                        phone_mac[0], phone_mac[1], phone_mac[2], phone_mac[3], phone_mac[4], phone_mac[5]);
            bt_pbap_client_connect_request(&bd, FALSE);
        }
        break;
    }

    /* 全部通话记录查询 (PBAP_CCH = ICH + OCH + MCH) */
    case SV_BT_CMD_QUERY_ALL_CALL:
    {
        SV_LOG_INFO("[HAL_BT] write: QUERY_ALL_CALL, connected=%u", (unsigned int)s_hal_bt_pbap.connected);
        sv_uint8_t phone_mac[6];
        BTS2S_BD_ADDR bd;
        if (!sv_bt_get_role_mac(SV_BT_ROLE_PHONE, phone_mac)) {
            SV_LOG_INFO("[HAL_BT] QUERY_ALL_CALL failed: no phone connected");
            break;
        }
        if (s_hal_bt_pbap.connected) {
            SV_LOG_INFO("[HAL_BT] PBAP already connected, set_pb directly");
            s_hal_bt_pbap.pending_repos     = (sv_uint8_t)PBAP_LOCAL;
            s_hal_bt_pbap.pending_phonebook = PBAP_CCH;
            s_hal_bt_pbap.state = SV_BT_PBAP_ST_SET_PATH;

            bt_pbap_pb_set_t set;   /* PBAP 设置电话本路径参数: 仓库 / 电话本对象 */

            set.repos      = (pbap_phone_repository_t)PBAP_LOCAL;
            set.phone_book = (pbap_phone_book_t)PBAP_CCH;
            (void)rt_device_control(s_bt_dev, BT_CONTROL_PBAP_SET_PB, &set);
        } else {
            s_hal_bt_pbap.pending_repos     = (sv_uint8_t)PBAP_LOCAL;
            s_hal_bt_pbap.pending_phonebook = PBAP_CCH;
            s_hal_bt_pbap.pending_request   = 1;
            bt_addr_convert_to_bts((bd_addr_t *)phone_mac, &bd);
            SV_LOG_INFO("[HAL_BT] PBAP CONNECT: %02X:%02X:%02X:%02X:%02X:%02X",
                        phone_mac[0], phone_mac[1], phone_mac[2], phone_mac[3], phone_mac[4], phone_mac[5]);
            bt_pbap_client_connect_request(&bd, FALSE);
        }
        break;
    }

    /* 删除指定经典蓝牙配对设备 */
    case SV_BT_CMD_DELETE_BT_PAIR_DEV:
        SV_LOG_INFO("[HAL_BT] write: DELETE_BT_PAIR_DEV");
        break;

    default:
        SV_LOG_INFO("[HAL_BT] write: unknown cmd=%d", (int)cmd);
        (void)params;
        (void)params_len;
        break;
    }

    return (sv_int32_t)SV_BT_OK;
}

/**
 * @brief 从蓝牙读取数据
 *
 * @details 当前为桩实现, 不执行实际接收, 恒返回 SV_BT_ERROR。
 *
 * @param[out]    data   接收数据缓冲区指针
 * @param[in]     len    期望读取的数据长度 (字节)
 *
 * @return 读取结果 (当前桩实现恒返回 SV_BT_ERROR)
 * @retval SV_BT_ERROR 读取未完成 (桩实现)
 */
sv_int32_t hal_bluetooth_read(sv_uint8_t *data, sv_uint32_t len)
{
    (void)data;
    (void)len;
    return (sv_int32_t)SV_BT_ERROR;
}

/* ---- HAL层事件回调 (仅保存指针, 由BSP通过set_event_callback注册) ---- */


/**
 * @brief 注册 HAL 层蓝牙事件回调
 *
 * @details 仅保存上层传入的回调函数指针, 供后续蓝牙事件向上传递时使用。
 *
 * @param[in]     callback  上层事件回调函数指针
 *
 * @return 无
 */
void hal_bluetooth_event_callback(sv_bluetooth_event_callback_t callback)
{
    s_hal_bt_callback = callback;
    SV_LOG_INFO("[HAL_BT] set event callback=%p\r\n", (void *)callback);
}

/* ======================================================================
 * BLE 上行数据通道实现 (初始化 + 数据回调)
 *   初始化: BLE 上电 → ble_serial_tran_init() 注册 GATT 服务 → 起广播
 *   回调  : 手机写入 → hal_bluetooth_ble_serial_tran_callback() → 回调上交上层
 *   数据不缓冲: 回调内需立即消费或拷贝(原缓冲在回调返回后即失效)
 *   上层按句柄中的 cate_id 区分业务(当前: 0x01 SOL2.0 投屏命令)
 * ====================================================================== */

/**
 * @brief BLE 上行数据通道串行传输回调 (各 cate_id 注册项共用同一处理入口)
 * @param event 串行传输事件 (OPEN/DATA/CLOSE/ERROR...)
 * @param data  事件数据指针 (类型随 event 而定)
 * @note 本函数被本文件内的各 cate_id 注册项引用(见文件末 SerialTranExport 注册),
 *       故不加 static; 通道区分靠 DATA 事件里的 data->cate_id
 * @note 运行在 BLE 协议栈上下文: 禁止阻塞/耗时操作/操作LVGL
 * @note 数据不缓冲: 直接回调上交, data 指针仅在本次回调内有效
 *       (SDK 回调返回后立即释放组装缓冲), 上层需立即消费或自行拷贝
 */
void hal_bluetooth_ble_serial_tran_callback(ble_serial_tran_event_t event, sv_uint8_t *data)
{
    ble_serial_tran_data_t *d;
    sv_bt_ble_data_t        frame;

    if (event != BLE_SERIAL_TRAN_DATA) {
        /* OPEN/CLOSE/ERROR 等事件暂不处理(需要时再补日志/状态) */
        return;
    }

    d = (ble_serial_tran_data_t *)data;
    if ((d == SV_NULL) || (d->data == SV_NULL) || (d->len == 0U)) {
        return;
    }

    if (s_hal_bt_ble_var.cb == SV_NULL) {
        return;     /* 上层未注册回调, 直接丢弃 */
    }

    frame.data         = d->data;
    frame.len          = d->len;
    frame.cate_id      = d->cate_id;
    frame.seq          = ++s_hal_bt_ble_var.seq;
    frame.timestamp_ms = (sv_uint32_t)((rt_tick_get() * 1000U) / RT_TICK_PER_SECOND);

    s_hal_bt_ble_var.cb(&frame);
}

/**
 * @brief 设置BLE上行数据就绪回调 (仅保存指针, 由BSP注册)
 * @param callback 数据回调函数指针 (输入, 传SV_NULL清除)
 */
void hal_bluetooth_ble_data_callback(sv_bt_ble_data_callback_t callback)
{
    s_hal_bt_ble_var.cb = callback;
    SV_LOG_INFO("[HAL_BT] set ble data callback=%p\r\n", (void *)callback);
}

/**
 * @brief 启动BLE上行数据通道 (起广播等待手机连接)
 * @return SV_BT_OK:成功(含"BLE未上电, 已登记待上电后自动起广播")
 * @note 数据不缓冲, 收到即经数据回调上交
 */
sv_bluetooth_err_t hal_bluetooth_ble_start(void)
{
    if (s_hal_bt_ble_var.is_started != 0U) {
        SV_LOG_INFO("[HAL_BT] ble_start: already started\r\n");
        return SV_BT_OK;
    }

    s_hal_bt_ble_var.is_started = 1U;

    if (s_hal_bt_ble_var.is_power_on == 0U) {
        /* BLE 控制器尚未上电: 只登记启动意图, 上电事件会通知线程补起广播 */
        SV_LOG_INFO("[HAL_BT] ble_start: BLE not power on yet, pending\r\n");
        return SV_BT_OK;
    }

    /* 已上电: 交给上电初始化线程执行, 保证"注册GATT服务 + 起广播"始终在同一上下文
       完成(且本接口即便在协议栈回调上下文被调用也不会死锁) */
    if (s_hal_bt_ble_pwr_sem.handle != SV_OS_NULL) {
        (void)sv_sem_release(s_hal_bt_ble_pwr_sem);
    }

    return SV_BT_OK;
}

/**
 * @brief 停止BLE上行数据通道 (停广播 + 状态复位)
 * @return SV_BT_OK
 */
sv_bluetooth_err_t hal_bluetooth_ble_stop(void)
{
    s_hal_bt_ble_var.is_started = 0U;
    hal_bt_ble_adv_stop();
    s_hal_bt_ble_var.state = SV_BT_BLE_STATE_IDLE;

    SV_LOG_INFO("[HAL_BT] ble_stop: adv stopped\r\n");
    hal_bt_ble_report_state();

    return SV_BT_OK;
}

/**
 * @brief BLE下行发送数据到手机 (串行传输, 超出MTU时由SDK自动分片)
 * @param[in] data 待发送数据指针 (输入, 不可为SV_NULL)
 *                 首字节为 cate_id (业务通道), 其后为业务负载, 由调用方自行组装
 * @param[in] len  数据总长度(字节, 含首字节 cate_id, 范围 2 ~ SV_BT_BLE_DATA_MAX_LEN+1)
 * @return SV_BT_OK:发送成功
 * @return SV_BT_ERROR_NOT_CONNECTED:当前无BLE连接(不缓存, 直接丢弃)
 * @return SV_BT_ERROR_PARAM:参数无效(空指针/长度越界)
 * @return SV_BT_ERROR_SEND_FAILED:协议栈写入失败(发送队列满/内存不足)
 * @note !!! 严禁在BLE协议栈回调上下文(事件回调/上行数据回调)中调用 !!!
 *       原因同文件头"上下文约束": ble_serial_tran_send_data() 内部经
 *       sibles_write_value() 发消息并等协议栈回执(sifli_sem_take),
 *       而回执由 sifli_mbox_process() 派发出的回调正是本函数的潜在调用点,
 *       在回调里调用 = 等自己返回 = 阻塞。
 * @note 同步等待协议栈回执, 大帧由SDK按MTU逐片发送并逐片等待, 耗时随长度增长;
 *       发送队列满时SDK内部最多重试20次(每次按连接间隔延时), 可能长时间阻塞,
 *       故本接口应在任务上下文调用(UI线程/业务线程/专用发送任务)
 * @note 帧格式由SDK串行传输服务封装: [cate_id(1B)][flag(1B)][len(2B)][data(nB)];
 *       本层仅把 data[0] 作为 cate_id 取出, 负载为 data+1 / len-1
 * @note 发送成功会打印实际负载长度与内容(hex; 仅前 HAL_BT_SEND_LOG_DUMP_MAX 字节,
 *       超出以 "..." 省略), 便于联调时确认下行数据
 */
sv_bluetooth_err_t hal_bluetooth_ble_send(const sv_uint8_t *data,
                                          sv_uint32_t len)
{
    ble_serial_tran_data_t tran;
    int                    ret;

    /* data[0]=cate_id + 至少1字节负载, 负载长度不得超过协议长度域上限(uint16) */
    if ((data == SV_NULL) || (len < 2U) ||
        (len > (SV_BT_BLE_DATA_MAX_LEN + 1U))) {
        SV_LOG_INFO("[HAL_BT] ble_send FAILED: bad param (data=%p len=%u)\r\n",
                    (const void *)data, (unsigned int)len);
        return SV_BT_ERROR_PARAM;
    }

    /* 未连接: 直接返回失败(下行无缓存/重传语义, 是否重发由调用方决定) */
    if ((s_hal_bt_ble_var.state != SV_BT_BLE_STATE_STREAMING) ||
        (s_hal_bt_ble_var.conn_idx == HAL_BT_BLE_CONN_IDX_INVALID)) {
        return SV_BT_ERROR_NOT_CONNECTED;
    }

    /* 单包容量闸门: MTU 未协商(默认 23, ATT 单包有效载荷 20B)时, 超过
       HAL_BT_BLE_SAFE_SINGLE_LEN 的帧会落入 SDK 分片路径 —— 实机表现为
       rt_memheap_free 断言(堆被写坏)后死机, 故此处**拒绝**而不是放行:
       由上层拆帧(CMD 70 已按 SV_CAST_SCREEN_TX_PAYLOAD_MAX 拆分)。
       MTU 协商到 HAL_BT_BLE_MTU_MAX_FRAME_MIN 以上后不再限制 */
    if ((s_hal_bt_ble_var.mtu < HAL_BT_BLE_MTU_MAX_FRAME_MIN)
        && (len > HAL_BT_BLE_SAFE_SINGLE_LEN)) {
        SV_LOG_INFO("[HAL_BT] ble_send REJECT: %uB > %uB (mtu=%u 未协商, 分片路径不可用)\r\n",
                    (unsigned int)len, (unsigned int)HAL_BT_BLE_SAFE_SINGLE_LEN,
                    (unsigned int)s_hal_bt_ble_var.mtu);
        return SV_BT_ERROR_PARAM;
    } else {
        /* 单包放得下 / MTU 已协商: 正常下发 */
    }

    tran.handle  = s_hal_bt_ble_var.conn_idx;
    tran.cate_id = data[0];                     /* 首字节=业务通道(调用方组装) */
    tran.len     = (uint16_t)(len - 1U);        /* 负载长度 = 总长度 - cate_id */
    tran.data    = (uint8_t *)(data + 1U);

    ret = ble_serial_tran_send_data(&tran);
    if (ret <= 0) {
        SV_LOG_INFO("[HAL_BT] ble_send FAILED: cate=0x%02X len=%u ret=%d\r\n",
                    (int)data[0], (unsigned int)(len - 1U), ret);
        return SV_BT_ERROR_SEND_FAILED;
    }

    /* 发送成功: 打印实际发出的负载长度与内容(hex; 超过 HAL_BT_SEND_LOG_DUMP_MAX 字节只提示) */
    {
        static const char hex_tab[] = "0123456789ABCDEF";
        char              hex[HAL_BT_SEND_LOG_DUMP_MAX * 3U + 1U];
        sv_uint32_t       dump_len = (tran.len < (uint16_t)HAL_BT_SEND_LOG_DUMP_MAX)
                                   ? (sv_uint32_t)tran.len : (sv_uint32_t)HAL_BT_SEND_LOG_DUMP_MAX;
        sv_uint32_t       i;

        for (i = 0U; i < dump_len; i++) {
            /* 负载首字节在 data[1](data[0] 为 cate_id, 已单独打印) */
            hex[i * 3U]      = hex_tab[(data[1U + i] >> 4U) & 0x0FU];
            hex[i * 3U + 1U] = hex_tab[data[1U + i] & 0x0FU];
            hex[i * 3U + 2U] = ' ';
        }
        hex[i * 3U] = '\0';

        SV_LOG_INFO("[HAL_BT] ble_send OK: cate=0x%02X len=%u data=[%s]%s\r\n",
                    (int)tran.cate_id,
                    (unsigned int)tran.len,
                    hex,
                    (tran.len > (uint16_t)dump_len) ? "..." : "");
    }

    return SV_BT_OK;
}

/* ======================================================================
 * BLE 上行数据通道实现(续): 广播 + cate_id 注册
 * ====================================================================== */

/* ---- 广播 (设备名 + 可连接广播, 自动重启) ---- */

/** @brief 广播事件回调 (仅打印结果, 便于排查) */
static sv_uint8_t hal_bt_ble_adv_event(sv_uint8_t event, void *context, void *data)
{
    (void)context;

    switch (event) {
    case SIBLES_ADV_EVT_ADV_STARTED: {
        sibles_adv_evt_startted_t *evt = (sibles_adv_evt_startted_t *)data;
        SV_LOG_INFO("[HAL_BT] ble adv started: status=%d mode=%d\r\n",
                    (int)evt->status, (int)evt->adv_mode);
        break;
    }
    case SIBLES_ADV_EVT_ADV_STOPPED: {
        sibles_adv_evt_stopped_t *evt = (sibles_adv_evt_stopped_t *)data;
        SV_LOG_INFO("[HAL_BT] ble adv stopped: reason=%d mode=%d\r\n",
                    (int)evt->reason, (int)evt->adv_mode);
        break;
    }
    default:
        break;
    }

    return 0;
}

SIBLES_ADVERTISING_CONTEXT_DECLAR(s_hal_bt_ble_adv_ctx);

/**
 * @brief 起广播 (手机端按 HAL_BT_BLE_DEV_NAME 搜索连接)
 */
static void hal_bt_ble_adv_start(void)
{
    sibles_advertising_para_t para;
    sv_uint8_t                ret;

    SV_LOG_INFO("[HAL_BT] ble adv start: name=%s interval=%u\r\n",
                HAL_BT_BLE_DEV_NAME, (unsigned int)HAL_BT_BLE_ADV_INTERVAL);

    rt_memset(&para, 0, sizeof(para));

    /* 设置本机设备名 */
    {
        ble_gap_dev_name_t *dev_name =
            (ble_gap_dev_name_t *)rt_malloc(sizeof(ble_gap_dev_name_t) +
                                            rt_strlen(HAL_BT_BLE_DEV_NAME));

        if (dev_name != SV_NULL) {
            dev_name->len = rt_strlen(HAL_BT_BLE_DEV_NAME);
            rt_memcpy(dev_name->name, HAL_BT_BLE_DEV_NAME, dev_name->len);
            ble_gap_set_dev_name(dev_name);
            rt_free(dev_name);
        }
    }

    para.own_addr_type                           = GAPM_STATIC_ADDR;
    para.config.adv_mode                         = SIBLES_ADV_CONNECT_MODE;
    para.config.mode_config.conn_config.duration = 0x0;
    para.config.mode_config.conn_config.interval = HAL_BT_BLE_ADV_INTERVAL;
    para.config.max_tx_pwr                       = 0x7F;
    para.config.is_auto_restart                  = 1;

    /* 广播数据: 完整设备名 */
    para.adv_data.completed_name =
        rt_malloc(rt_strlen(HAL_BT_BLE_DEV_NAME) + sizeof(sibles_adv_type_name_t));
    if (para.adv_data.completed_name != SV_NULL) {
        para.adv_data.completed_name->name_len = rt_strlen(HAL_BT_BLE_DEV_NAME);
        rt_memcpy(para.adv_data.completed_name->name, HAL_BT_BLE_DEV_NAME,
                  para.adv_data.completed_name->name_len);
    }

    para.evt_handler = hal_bt_ble_adv_event;

    ret = sibles_advertising_init(s_hal_bt_ble_adv_ctx, &para);
    if (ret == SIBLES_ADV_NO_ERR) {
        sibles_advertising_start(s_hal_bt_ble_adv_ctx);
        SV_LOG_INFO("[HAL_BT] ble adv start requested\r\n");
    } else {
        SV_LOG_INFO("[HAL_BT] ble adv init FAILED: ret=%d\r\n", (int)ret);
    }

    /* 广播数据已在 init 内组装并拷入SDK自有缓冲(bf0_sibles_advertising.c
       sibles_advertising_data_compose: bt_mem_alloc + memcpy), 此处可安全释放;
       不释放则每次 start 泄漏一份设备名缓冲 */
    if (para.adv_data.completed_name != SV_NULL) {
        rt_free(para.adv_data.completed_name);
        para.adv_data.completed_name = SV_NULL;
    }
}

/** @brief 停广播 */
static void hal_bt_ble_adv_stop(void)
{
    sibles_advertising_stop(s_hal_bt_ble_adv_ctx);
}

/* ---- BLE 上行数据通道注册 (0x01 版本请求应答/投屏命令) ----
 * @note 此处不用 SDK 的 BLE_SERIAL_TRAN_EXPORT 宏: 该宏展开后符号名固定为
 *       _serial_tran_export, 同一 .c 文件里写多次会重定义编译报错。
 *       下面即该宏的原样展开(同类型/同段/同初始化顺序), 只是符号名各异,
 *       便于在本文件内注册多个 cate_id(后续新增通道按同样方式追加);
 *       各通道共用同一个处理入口, 函数内按 DATA 事件的 cate_id 区分。
 * @note 与 App 侧同名 cate_id 注册互斥 (重复注册时 SDK 分发"命中即 break",
 *       实际生效者取决于链接顺序)。
 * @note !!! 0x01 (SV_BT_BLE_CATE_DFU) 必须在此注册 !!!
 *       SDK 的 ble_serial_callback_data_notify() 是按 cate_id 在本表里线性查找,
 *       命中才回调; 未注册的 cate 会被**静默丢弃**(日志现象: 打印 "cb_id 1" 及全表
 *       注册项后, 没有任何回调进来)。手机端版本请求走 0x01, 故此前收不到。
 * @note 风险: 0x01 在 SDK 里是 BLE_DFU/OTA 通道, SDK 侧也有
 *       BLE_SERIAL_TRAN_EXPORT(BLE_DFU_CATEID, ...)(受 BSP_BLE_SIBLES 等条件编译)。
 *       若日后启用 SDK DFU, 两边会重复注册, 生效者取决于链接顺序 ——
 *       启用 SDK DFU 时应删除本条注册。 */
RT_USED static const ble_serial_tran_export_t s_hal_bt_ble_reg_dfu SECTION("SerialTranExport") =
{
    hal_bluetooth_ble_serial_tran_callback, SV_BT_BLE_CATE_DFU      /* 0x01 版本请求/应答 */
};


