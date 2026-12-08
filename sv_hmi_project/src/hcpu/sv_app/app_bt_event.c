/**
 ******************************************************************************
 * @file   app_bt_event.c
 * @brief  HCPU 侧 BT 事件处理: 直接在 HCPU 上驱动经典蓝牙, 不再经 LCPU/IPC
 *
 * 设计:
 *   - BT 经典蓝牙协议栈(BTS2)运行在 HCPU, 直接调用 bt_interface_* 底层 API
 *   - UI 调用 sv_bt_send_scan_start()/sv_bt_send_scan_stop() 触发扫描
 *   - BT notify 回调(sv_bt_interface_event_handler) 直接把结果打印/上报, 无需 IPC
 *
 * 注意: 依赖 BTS2 协议栈(bts2_app_inc.h)在 HCPU 固件中链接可用
 ******************************************************************************
*/
#include "sv_user_app.h"
#include "app_bt_event.h"
#include "bts2_app_inc.h"
#include "bt_connection_manager.h"   /* bt_cm_get_bonded_dev / bt_cm_delete_bonded_devs* */
#include <string.h>
#include "bf0_sibles.h"
#include "bf0_ble_common.h"
#include "bf0_ble_gap.h"
#include "mem_section.h"
/* RT_USING_FINSH 是 RT-Thread 的宏: 表示当前固件编译时启用了 finsh 组件
 * (命令行 shell / msh)。只有在该宏被定义时, MSH_CMD_EXPORT 等命令导出
 * 宏才会生成有效代码; 若未定义, 本文件中的 shell 命令段将被整体跳过,
 * 从而避免因未启用 finsh 而编译报错。 */
#ifdef RT_USING_FINSH
#include <finsh.h>
#endif

/* ======================================================================
 * PBAP 电话本/通话记录 编译开关兼容
 *   proj.conf 中通过 CONFIG_CFG_PBAP_CLT=y 开启 PBAP 功能; 而 SDK 的
 *   PBAP 接口头文件(bts2_app_pbap_c.h 等)以 CFG_PBAP_CLT 宏判定, 这里做
 *   兼容, 保证两种宏命名都能正确编译 PBAP 相关代码与 shell 命令。
 * ====================================================================== */
#if defined(CONFIG_CFG_PBAP_CLT) && !defined(CFG_PBAP_CLT)
#define CFG_PBAP_CLT
#endif

#ifdef CFG_PBAP_CLT
#include "bts2_app_pbap_c.h"
#endif

/* ======================================================================
 * HFP 通话语音转发 (手机HF <-> 耳机AG)
 *   依赖 CFG_BT_VOICE_RELAY: 在 proj.conf 中通过 CONFIG_CFG_BT_VOICE_RELAY=y
 *   开启。原 bt_hfp_relay_mgr.c (SDK 示例附带的应用层源码) 实现了这套转发;
 *   为不依赖该外部示例文件, 这里把同等逻辑内联到本文件, 函数统一加
 *   sv_bt_hfp_relay_ 前缀, 直接调用 SDK 底层 API:
 *     - hfp_audio_relay_option()    把通话语音转发给耳机
 *     - bt_hfp_connect_audio()/bt_hfp_disconnect_audio() 建立/断开耳机语音链路
 *     - bt_interface_* 系列完成 HF/AG 事件应答
 *   SCO 断开(通话挂断)时额外触发 sv_bt_a2dp_relay_resume_after_call() 恢复双 SNK 音乐。
 * ====================================================================== */
#ifdef CFG_BT_VOICE_RELAY
#include "hfp_audio_api.h"
#if defined(AUDIO_USING_MANAGER)
#include "audio_server.h"
#endif

/* 以下类型/结构/宏等同原 bt_hfp_relay_mgr.h, 内联以避免依赖外部示例文件 */
#define SV_BT_HFP_RELAY_INVALID_CHANNEL    0xffff

typedef struct
{
    uint16_t            type;
    uint16_t            event_id;
    uint16_t            data_len;
    uint8_t             *data;
} sv_bt_hfp_relay_notify_data_t;

typedef enum
{
    SV_BT_HFP_RELAY_CLCC_STATUS_START      = 0x00,
    SV_BT_HFP_RELAY_CLCC_STATUS_IN_PROGRESS,
    SV_BT_HFP_RELAY_CLCC_STATUS_COMPLETE,
} sv_bt_hfp_relay_clcc_status_t;

typedef struct
{
    uint16_t                hf_channel;
    uint16_t                ag_channel;
    hfp_cind_status_t       cind_status;
    hfp_phone_number_t      local_phone_num;
    hfp_phone_call_info_t   remote_call;
    hfp_remote_calls_info_t remote_calls;
    uint8_t                 has_local_phone_num;
    uint8_t                 has_remote_call;
    uint8_t                 pending_ag_make_call;
    uint8_t                 phone_vgs;
    uint8_t                 phone_vgm;
    uint8_t                 phone_bsir;
    uint8_t                 phone_bvra;
    uint8_t                 hfp_ag_sco_state;
    bt_notify_device_mac_t  hf_mac;
    bt_notify_device_mac_t  ag_mac;
    bt_notify_device_mac_t  call_audio_mac;   /* 通话语音(AG SCO)实际推流目标 MAC, 固定为耳机1(主), 见 sv_bt_hfp_relay_get_call_audio_mac */
} sv_bt_hfp_relay_context_t;

/* 前向声明, 避免调用顺序导致的隐式声明告警 */
/* ===== HFP 语音转发(HF<->AG)上下文与通话状态同步接口(模块内部) ===== */

/**
 * @brief 获取 HFP 转发全局上下文单例
 * @return 指向 sv_bt_hfp_relay_context_t 的指针, 各函数通过它读写通道号/CIND 状态/缓存通话等信息
 */
sv_bt_hfp_relay_context_t *sv_bt_hfp_relay_get_context(void);

/**
 * @brief 启动获取远端通话列表(CLCC)
 * @note  首次创建并启动一个 100ms 单次软定时器; 到期后拉取远端当前通话信息,
 *        若上一轮 CLCC 尚未完成则重新触发, 用于保证 AG 侧通话列表与手机一致。
 */
void sv_bt_hfp_relay_start_get_clcc(void);

/**
 * @brief 清空缓存的远端通话信息
 * @note  复位 remote_call / remote_calls / has_remote_call, 在 HF 通道断开或通话状态整体重置时调用。
 */
void sv_bt_hfp_relay_reset_cached_call(void);

/**
 * @brief 缓存本机(AG 侧)电话号码
 * @param number     号码内容指针
 * @param number_len 号码长度(超过 PHONE_NUM_LEN 时按 PHONE_NUM_LEN-1 截断并补 '\0')
 */
void sv_bt_hfp_relay_cache_local_phone_num(uint8_t *number, uint16_t number_len);

/**
 * @brief 从"全部通话状态"通知一次性刷新 CIND 各指示项
 * @param call_status 包含 call/callsetup/callheld/service/signal/batt/roam 的全局通话状态结构体
 */
void sv_bt_hfp_relay_update_cind_from_all_status(bt_notify_all_call_status *call_status);

/**
 * @brief 按单个 CIND 指示类型增量更新对应字段
 * @param type CIND 指示类型(HFP_AG_CIND_*_TYPE, 如 service/call/callsetup/batt/signal/roam/callheld)
 * @param val  该指示的新值
 */
void sv_bt_hfp_relay_update_cind_by_indicator(uint8_t type, uint8_t val);

/**
 * @brief 把当前通话状态同步给 AG 侧
 * @note  组装 CIND + 远端号码为 HFP_CALL_INFO_T, 经 bt_interface_phone_state_changed 上报,
 *        用于耳机/手机显示来电与通话状态(需 ag_channel 有效, 否则直接返回)。
 */
void sv_bt_hfp_relay_notify_ag_call_state(void);

/**
 * @brief 缓存一条远端通话列表项(CLCC)
 * @param clcc_info 单条 CLCC 指示(idx/dir/st/mode/mpty/号码), 写入上下文 remote_call 并置 has_remote_call=1
 */
void sv_bt_hfp_relay_cache_remote_call(bt_notify_clcc_ind_t *clcc_info);

/**
 * @brief 处理 HFP AT 命令确认(confirmation)结果
 * @param cmd_id AT 命令类型(HFP_HF_AT_CIND/CHLD/CLIP/CCWA/BVRA/CLCC/ATA 等)
 * @param res    命令执行结果(0 成功 / 非 0 失败)
 * @note  CLCC 完成时把缓存的远端通话信息经 bt_interface_remote_call_info_res 回报给 AG。
 */
void sv_bt_hfp_relay_handle_at_cmd_cfm(uint8_t cmd_id, uint8_t res);

/**
 * @brief 取通话语音链路(AG SCO)的目标 MAC(优先耳机1/主, 回退 ag_mac)
 * @note  前向声明, 因实现位于 sv_bt_get_role_mac 之后, 而 SCO 处理分支需提前调用。
 */
static sv_bool_t sv_bt_hfp_relay_get_call_audio_mac(bt_notify_device_mac_t *mac);

/* ===================== 双耳机对讲模块 (Intercom) =====================
 * 设计: 进入对讲后, 板子作为 AG 分别与两路耳机(ear1/ear2)建立语音链路(SCO),
 *   再用 hfp_audio_relay_option() 把两路 AG SCO 的语音互相路由, 实现双耳机对讲。
 *   对讲激活期间, 原"手机<->耳机通话转发"被屏蔽(见 sv_bt_common_event_handler
 *   与 sv_bt_interface_event_handler 中的分流), bt_hfp_relay_mgr 源码不动。
 * ==================================================================== */
typedef enum
{
    SV_BT_INTERCOM_IDLE   = 0,
    SV_BT_INTERCOM_ACTIVE = 1,
} sv_bt_intercom_state_t;

typedef struct
{
    sv_bt_intercom_state_t state;       /* 对讲状态                  */
    sv_uint8_t             sco_up_count;/* 已建立的对讲 SCO 链路数    */
    sv_uint8_t             ear1_mac[6]; /* 耳机1 MAC                 */
    sv_uint8_t             ear2_mac[6]; /* 耳机2 MAC                 */
} sv_bt_intercom_t;

static sv_bt_intercom_t s_intercom =
{
    .state        = SV_BT_INTERCOM_IDLE,
    .sco_up_count = 0,
    .ear1_mac     = {0},
    .ear2_mac     = {0},
};

/* 前置声明: 实现见文件末尾 Shell 命令区之前(CFG_BT_VOICE_RELAY 段内) */
static void sv_bt_intercom_handle_sco_event(uint16_t event_id,
                                            bt_notify_device_sco_info_t *sco_info);

/* ===== HFP 语音转发内联实现(逻辑等同 SDK 示例 bt_hfp_relay_mgr.c) ===== */

static rt_timer_t s_sv_hfp_relay_clcc_timer = NULL;
static uint8_t    s_sv_hfp_relay_clcc_process_status = SV_BT_HFP_RELAY_CLCC_STATUS_COMPLETE;

static sv_bt_hfp_relay_context_t s_sv_hfp_relay_ctx =
{
    .hf_channel = SV_BT_HFP_RELAY_INVALID_CHANNEL,
    .ag_channel = SV_BT_HFP_RELAY_INVALID_CHANNEL,
    .cind_status =
    {
        .service_status = 1,
        .call = 0,
        .callsetup = 0,
        .batt_level = 5,
        .signal = 5,
        .roam_status = 0,
        .callheld = 0,
    },
};

void sv_bt_hfp_relay_mgr_init(void)
{
    memset(&s_sv_hfp_relay_ctx, 0, sizeof(s_sv_hfp_relay_ctx));
    s_sv_hfp_relay_ctx.hf_channel = SV_BT_HFP_RELAY_INVALID_CHANNEL;
    s_sv_hfp_relay_ctx.ag_channel = SV_BT_HFP_RELAY_INVALID_CHANNEL;
    s_sv_hfp_relay_ctx.cind_status.service_status = 1;
    s_sv_hfp_relay_ctx.cind_status.batt_level = 5;
    s_sv_hfp_relay_ctx.cind_status.signal = 5;
    s_sv_hfp_relay_ctx.remote_calls.calls = &s_sv_hfp_relay_ctx.remote_call;
    s_sv_hfp_relay_clcc_process_status = SV_BT_HFP_RELAY_CLCC_STATUS_COMPLETE;
}

void sv_bt_hfp_relay_handle_sco_event(uint16_t event_id, bt_notify_device_sco_info_t *sco_info)
{
    sv_bt_hfp_relay_context_t *ctx = sv_bt_hfp_relay_get_context();

    if ((NULL == sco_info) || (NULL == ctx))
    {
        return;
    }

    SV_LOG_INFO("HFP relay sco event:%d type:%d channel:%d res:%d", event_id, sco_info->sco_type,
                sco_info->profile_channel, sco_info->sco_res);

    switch (event_id)
    {
    case BT_NOTIFY_COMMON_SCO_CONNECTED:
    {
#ifdef CFG_BT_VOICE_RELAY
        hfp_audio_relay_option(&sco_info->para, 1);
        if (sco_info->sco_type == BT_NOTIFY_HFP_HF)
        {
            sv_bt_hfp_relay_context_t *ctx = sv_bt_hfp_relay_get_context();
            if (!ctx->hfp_ag_sco_state)
            {
                bt_notify_device_mac_t call_mac;
                BTS2S_BD_ADDR dest_addr;
                /* 通话语音只转发给耳机1(主): 单/双耳机场景均只建耳机1 的 SCO */
                if (sv_bt_hfp_relay_get_call_audio_mac(&call_mac))
                {
                    memcpy(ctx->call_audio_mac.addr, call_mac.addr, sizeof(call_mac.addr));
                    bt_addr_convert_to_bts((bd_addr_t *)&call_mac, &dest_addr);
                    bt_hfp_connect_audio(&dest_addr);
                }
            }
        }
        else if (sco_info->sco_type == BT_NOTIFY_HFP_AG)
        {
            sv_bt_hfp_relay_context_t *ctx = sv_bt_hfp_relay_get_context();
            ctx->hfp_ag_sco_state = 1;
        }
#endif
        break;
    }

    case BT_NOTIFY_COMMON_SCO_DISCONNECTED:
    {
#ifdef CFG_BT_VOICE_RELAY
        hfp_audio_relay_option(&sco_info->para, 0);
        if (sco_info->sco_type == BT_NOTIFY_HFP_HF)
        {
            sv_bt_hfp_relay_context_t *ctx = sv_bt_hfp_relay_get_context();
            if (ctx->hfp_ag_sco_state)
            {
                BTS2S_BD_ADDR dest_addr;
                bt_notify_device_mac_t call_mac;
                /* 只断开耳机1(主)的语音链路, 与 connect 时同一目标 */
                memcpy(call_mac.addr, ctx->call_audio_mac.addr, sizeof(call_mac.addr));
                bt_addr_convert_to_bts((bd_addr_t *)&call_mac, &dest_addr);
                bt_hfp_disconnect_audio(&dest_addr);
                memset(&ctx->call_audio_mac, 0, sizeof(ctx->call_audio_mac));
            }
        }
        else if (sco_info->sco_type == BT_NOTIFY_HFP_AG)
        {
            sv_bt_hfp_relay_context_t *ctx = sv_bt_hfp_relay_get_context();
            ctx->hfp_ag_sco_state = 0;
        }
#endif
#ifdef CFG_AV_SHARING
        /* ============================================================
         * [集成] 电话(语音通话)结束后自恢复 A2DP 双 SNK 音乐转发
         * ------------------------------------------------------------
         * 此处是"电话后自恢复"功能的唯一触发入口:
         *   - 通话期间源流(A2DP)被协议栈挂起, 两路 SNK 耳机音乐静音;
         *   - SCO 断开 = 电话已挂断, 立即调用自恢复函数重新拉起源流
         *     并重启转发泵 bt_avsrc_sharing, 无需用户重新操作播放。
         * 仅当 CFG_AV_SHARING(双 SNK 转发)开启时此分支参与编译。
         * ============================================================ */
        sv_bt_a2dp_relay_resume_after_call();
#endif
        break;
    }
    default:
        break;
    }
}

sv_bt_hfp_relay_context_t *sv_bt_hfp_relay_get_context(void)
{
    return &s_sv_hfp_relay_ctx;
}

uint16_t sv_bt_hfp_relay_get_hf_channel(void)
{
    return s_sv_hfp_relay_ctx.hf_channel;
}

uint16_t sv_bt_hfp_relay_get_ag_channel(void)
{
    return s_sv_hfp_relay_ctx.ag_channel;
}

void sv_bt_hfp_relay_set_hf_channel(uint16_t channel, bt_notify_device_mac_t *mac)
{
    s_sv_hfp_relay_ctx.hf_channel = channel;
    bmemcpy(&s_sv_hfp_relay_ctx.hf_mac, mac, sizeof(bt_notify_device_mac_t));
}

void sv_bt_hfp_relay_set_ag_channel(uint16_t channel, bt_notify_device_mac_t *mac)
{
    s_sv_hfp_relay_ctx.ag_channel = channel;
    bmemcpy(&s_sv_hfp_relay_ctx.ag_mac, mac, sizeof(bt_notify_device_mac_t));
}

void sv_bt_hfp_relay_clear_hf_channel(uint16_t channel)
{
    if (s_sv_hfp_relay_ctx.hf_channel == channel)
    {
        s_sv_hfp_relay_ctx.hf_channel = SV_BT_HFP_RELAY_INVALID_CHANNEL;
        sv_bt_hfp_relay_reset_cached_call();
        memset(&s_sv_hfp_relay_ctx.local_phone_num, 0, sizeof(s_sv_hfp_relay_ctx.local_phone_num));
        s_sv_hfp_relay_ctx.has_local_phone_num = 0;
        s_sv_hfp_relay_ctx.pending_ag_make_call = 0;
    }
}

void sv_bt_hfp_relay_clear_ag_channel(uint16_t channel)
{
    if (s_sv_hfp_relay_ctx.ag_channel == channel)
    {
        s_sv_hfp_relay_ctx.ag_channel = SV_BT_HFP_RELAY_INVALID_CHANNEL;
        s_sv_hfp_relay_ctx.pending_ag_make_call = 0;
    }
}

void sv_bt_hfp_relay_reset_cached_call(void)
{
    memset(&s_sv_hfp_relay_ctx.remote_call, 0, sizeof(s_sv_hfp_relay_ctx.remote_call));
    s_sv_hfp_relay_ctx.remote_calls.num_call = 0;
    s_sv_hfp_relay_ctx.remote_calls.calls = &s_sv_hfp_relay_ctx.remote_call;
    s_sv_hfp_relay_ctx.has_remote_call = 0;
}

void sv_bt_hfp_relay_cache_local_phone_num(uint8_t *number, uint16_t number_len)
{
    uint16_t number_size = number_len;

    memset(&s_sv_hfp_relay_ctx.local_phone_num, 0, sizeof(s_sv_hfp_relay_ctx.local_phone_num));
    if (number_size >= PHONE_NUM_LEN)
    {
        number_size = PHONE_NUM_LEN - 1;
    }
    memcpy(s_sv_hfp_relay_ctx.local_phone_num.phone_number, number, number_size);
    s_sv_hfp_relay_ctx.local_phone_num.phone_number[number_size] = '\0';
    s_sv_hfp_relay_ctx.local_phone_num.type = PHONE_NUMBER_TYPE_UNKNOWN;
    s_sv_hfp_relay_ctx.has_local_phone_num = 1;
}

void sv_bt_hfp_relay_update_cind_from_all_status(bt_notify_all_call_status *call_status)
{
    s_sv_hfp_relay_ctx.cind_status.call = call_status->call_status;
    s_sv_hfp_relay_ctx.cind_status.callsetup = call_status->callsetup_status;
    s_sv_hfp_relay_ctx.cind_status.callheld = call_status->callheld_status;
    s_sv_hfp_relay_ctx.cind_status.service_status = call_status->service;
    s_sv_hfp_relay_ctx.cind_status.signal = call_status->signal;
    s_sv_hfp_relay_ctx.cind_status.batt_level = call_status->batt_level;
    s_sv_hfp_relay_ctx.cind_status.roam_status = call_status->roam;
}

void sv_bt_hfp_relay_update_cind_by_indicator(uint8_t type, uint8_t val)
{
    switch (type)
    {
    case HFP_AG_CIND_SERVICE_TYPE:
        s_sv_hfp_relay_ctx.cind_status.service_status = val;
        break;
    case HFP_AG_CIND_CALL_TYPE:
        s_sv_hfp_relay_ctx.cind_status.call = val;
        break;
    case HFP_AG_CIND_CALLSETUP_TYPE:
        s_sv_hfp_relay_ctx.cind_status.callsetup = val;
        break;
    case HFP_AG_CIND_BATT_TYPE:
        s_sv_hfp_relay_ctx.cind_status.batt_level = val;
        break;
    case HFP_AG_CIND_SIGNAL_TYPE:
        s_sv_hfp_relay_ctx.cind_status.signal = val;
        break;
    case HFP_AG_CIND_ROAM_TYPE:
        s_sv_hfp_relay_ctx.cind_status.roam_status = val;
        break;
    case HFP_AG_CIND_CALLHELD_TYPE:
        s_sv_hfp_relay_ctx.cind_status.callheld = val;
        break;
    default:
        break;
    }
}

void sv_bt_hfp_relay_notify_ag_call_state(void)
{
    uint8_t phone_len = 0;
    hfp_phone_call_info_t *call = &s_sv_hfp_relay_ctx.remote_call;

    if (SV_BT_HFP_RELAY_INVALID_CHANNEL == s_sv_hfp_relay_ctx.ag_channel)
    {
        return;
    }

    if (s_sv_hfp_relay_ctx.has_remote_call)
    {
        phone_len = strlen(call->phone_info.phone_number);
        if (phone_len >= PHONE_NUM_LEN)
        {
            phone_len = PHONE_NUM_LEN - 1;
        }
    }

    HFP_CALL_INFO_T *call_info = rt_malloc(sizeof(HFP_CALL_INFO_T) + phone_len);
    RT_ASSERT(call_info);
    memset(call_info, 0, sizeof(HFP_CALL_INFO_T) + phone_len);

    call_info->mux_id = (uint8_t)s_sv_hfp_relay_ctx.ag_channel;
    call_info->num_active = s_sv_hfp_relay_ctx.cind_status.call;
    call_info->num_held = s_sv_hfp_relay_ctx.cind_status.callheld;
    call_info->callsetup_state = s_sv_hfp_relay_ctx.cind_status.callsetup;
    call_info->phone_type = call->phone_info.type ? call->phone_info.type : PHONE_NUMBER_TYPE_UNKNOWN;
    call_info->phone_len = phone_len;
    if (phone_len)
    {
        memcpy(call_info->phone_number, call->phone_info.phone_number, phone_len);
    }

    bt_interface_phone_state_changed(call_info);
    rt_free(call_info);
}

void sv_bt_hfp_relay_cache_remote_call(bt_notify_clcc_ind_t *clcc_info)
{
    hfp_phone_call_info_t *call = &s_sv_hfp_relay_ctx.remote_call;

    memset(call, 0, sizeof(*call));
    call->call_idx = clcc_info->idx;
    call->call_dir = clcc_info->dir;
    call->call_status = clcc_info->st;
    call->call_mode = clcc_info->mode;
    call->call_mtpty = clcc_info->mpty;
    call->phone_info.type = clcc_info->phone_number_type ? clcc_info->phone_number_type : PHONE_NUMBER_TYPE_UNKNOWN;

    if (clcc_info->number_size)
    {
        uint8_t number_size = clcc_info->number_size;
        if (number_size >= PHONE_NUM_LEN)
        {
            number_size = PHONE_NUM_LEN - 1;
        }
        memcpy(call->phone_info.phone_number, clcc_info->number, number_size);
        call->phone_info.phone_number[number_size] = '\0';
    }

    s_sv_hfp_relay_ctx.remote_calls.num_call = 1;
    s_sv_hfp_relay_ctx.remote_calls.calls = call;
    s_sv_hfp_relay_ctx.has_remote_call = 1;
}

static void sv_bt_hfp_relay_clcc_timeout(void *parameter)
{
    if (SV_BT_HFP_RELAY_CLCC_STATUS_START == s_sv_hfp_relay_clcc_process_status)
    {
        bt_interface_get_ph_num_by_id(s_sv_hfp_relay_ctx.hf_channel);
    }
    else
    {
        SV_LOG_INFO("%s:start clcc get again!", __func__);
        sv_bt_hfp_relay_start_get_clcc();
    }
}

void sv_bt_hfp_relay_start_get_clcc(void)
{
    if (NULL == s_sv_hfp_relay_clcc_timer)
    {
        s_sv_hfp_relay_clcc_timer = rt_timer_create("bt_clcc", sv_bt_hfp_relay_clcc_timeout,
                                      &s_sv_hfp_relay_clcc_process_status,
                                      rt_tick_from_millisecond(100),
                                      RT_TIMER_FLAG_ONE_SHOT | RT_TIMER_FLAG_SOFT_TIMER);
    }

    RT_ASSERT(s_sv_hfp_relay_clcc_timer);
    if (SV_BT_HFP_RELAY_CLCC_STATUS_COMPLETE == s_sv_hfp_relay_clcc_process_status)
    {
        s_sv_hfp_relay_clcc_process_status = SV_BT_HFP_RELAY_CLCC_STATUS_START;
    }
    rt_timer_stop(s_sv_hfp_relay_clcc_timer);
    rt_timer_start(s_sv_hfp_relay_clcc_timer);
}

void sv_bt_hfp_relay_handle_at_cmd_cfm(uint8_t cmd_id, uint8_t res)
{
    switch (cmd_id)
    {
    case HFP_HF_AT_CIND_STATUS:
        SV_LOG_INFO("get remote all call status complete %d", res);
        break;
    case HFP_HF_AT_CHLD_CMD:
        SV_LOG_INFO("control remote three_waiting call complete %d", res);
        break;
    case HFP_HF_AT_CLIP:
        SV_LOG_INFO("open remote incoming call notify complete %d", res);
        break;
    case HFP_HF_AT_CCWA:
        SV_LOG_INFO("open remote the second incoming call notify complete %d", res);
        break;
    case HFP_HF_AT_BVRA:
        SV_LOG_INFO("start / stop phone voice recognition complete %d", res);
        break;
    case HFP_HF_AT_CLCC:
        SV_LOG_INFO("get remote all call information complete %d", res);
        s_sv_hfp_relay_clcc_process_status = SV_BT_HFP_RELAY_CLCC_STATUS_COMPLETE;
        if (SV_BT_HFP_RELAY_INVALID_CHANNEL != s_sv_hfp_relay_ctx.ag_channel)
        {
            bt_interface_remote_call_info_res(s_sv_hfp_relay_ctx.ag_channel, &s_sv_hfp_relay_ctx.remote_calls);
        }
        break;
    case HFP_HF_AT_ATA:
        SV_LOG_INFO("answer a call complete %d", res);
        break;
    case HFP_HF_AT_CHUP:
        SV_LOG_INFO("hangup a call complete %d", res);
        break;
    case HFP_HF_AT_ATD:
        SV_LOG_INFO("make a call complete %d", res);
        if (s_sv_hfp_relay_ctx.pending_ag_make_call &&
                (SV_BT_HFP_RELAY_INVALID_CHANNEL != s_sv_hfp_relay_ctx.ag_channel))
        {
            s_sv_hfp_relay_ctx.pending_ag_make_call = 0;
            bt_interface_make_call_res(s_sv_hfp_relay_ctx.ag_channel, res);
        }
        break;
    case HFP_HF_AT_BLDN:
        SV_LOG_INFO("make a callback complete %d", res);
        break;
    case HFP_HF_AT_VTS:
        SV_LOG_INFO("send a DTMF key complete %d", res);
        break;
    case HFP_HF_AT_VGS:
        SV_LOG_INFO("change volume value complete %d", res);
        break;
    case HFP_HF_AT_BCC:
        break;
    case HFP_HF_AT_CNUM:
        SV_LOG_INFO("get remote local phone number complete %d", res);
        break;
    case HFP_HF_AT_BATT_UPDATE:
        SV_LOG_INFO("update local battery level complete %d", res);
        break;
    default:
        break;
    }
}

int sv_bt_hfp_relay_ag_event_handle(sv_bt_hfp_relay_notify_data_t *msg)
{
    sv_bt_hfp_relay_context_t *ctx = sv_bt_hfp_relay_get_context();

    if ((NULL == msg) || (NULL == ctx))
    {
        return -RT_EINVAL;
    }

    switch (msg->event_id)
    {
    case BT_NOTIFY_AG_PROFILE_CONNECTED:
    {
        bt_notify_profile_state_info_t *profile_info = (bt_notify_profile_state_info_t *)msg->data;
        sv_bt_hfp_relay_set_ag_channel(profile_info->profile_channel, &profile_info->mac);

        bt_interface_conn_to_source_ext((unsigned char *)&profile_info->mac, BT_PROFILE_AVRCP);

        SV_LOG_INFO("HFP AG connected");
        break;
    }
    case BT_NOTIFY_AG_PROFILE_DISCONNECTED:
    {
        bt_notify_profile_state_info_t *profile_info = (bt_notify_profile_state_info_t *)msg->data;
        sv_bt_hfp_relay_clear_ag_channel(profile_info->profile_channel);
        SV_LOG_INFO("HFP AG disconnected");
        break;
    }
    case BT_NOTIFY_AG_MAKE_CALL_REQ:
    {
        bt_notify_ag_at_arg_t *at_arg = (bt_notify_ag_at_arg_t *)msg->data;
        if ((SV_BT_HFP_RELAY_INVALID_CHANNEL != ctx->hf_channel) && at_arg->payload_len)
        {
            ctx->pending_ag_make_call = 1;
            bt_interface_hf_out_going_call_by_id(s_sv_hfp_relay_ctx.hf_channel, at_arg->payload_len, at_arg->payload);
        }
        else
        {
            bt_interface_make_call_res(ctx->ag_channel, BTS2_FAILED);
        }
        break;
    }
    case BT_NOTIFY_AG_ANSWER_CALL_REQ:
    {
        if (SV_BT_HFP_RELAY_INVALID_CHANNEL != ctx->hf_channel)
        {
            bt_interface_start_hf_answer_req_send_by_id(ctx->hf_channel);
        }
        break;
    }
    case BT_NOTIFY_AG_HANGUP_CALL_REQ:
    {
        if (SV_BT_HFP_RELAY_INVALID_CHANNEL != ctx->hf_channel)
        {
            bt_interface_handup_call_by_id(ctx->hf_channel);
        }
        break;
    }
    case BT_NOTIFY_AG_RECV_DTMF_KEY:
    {
        bt_notify_ag_at_arg_t *at_arg = (bt_notify_ag_at_arg_t *)msg->data;
        char key = at_arg->payload_len ? at_arg->payload[0] : 0;
        if ((SV_BT_HFP_RELAY_INVALID_CHANNEL != ctx->hf_channel) && key)
        {
            bt_interface_start_dtmf_req_send_by_id(ctx->hf_channel, key);
        }
        break;
    }
    case BT_NOTIFY_AG_VOLUME_CHANGE:
    {
        bt_notify_ag_at_arg_t *at_arg = (bt_notify_ag_at_arg_t *)msg->data;
        if ((SV_BT_HFP_RELAY_INVALID_CHANNEL != ctx->hf_channel) && at_arg->payload_len)
        {
            bt_interface_set_speaker_volume_by_id(ctx->hf_channel, at_arg->payload[0]);
#if defined(AUDIO_USING_MANAGER)
            audio_server_set_private_volume(AUDIO_TYPE_BT_VOICE, at_arg->payload[0]);
#endif
        }
        break;
    }
    case BT_NOTIFY_AG_GET_INDICATOR_STATUS_REQ:
    {
        bt_notify_ag_at_arg_t *at_arg = (bt_notify_ag_at_arg_t *)msg->data;
        if ((SV_BT_HFP_RELAY_INVALID_CHANNEL != ctx->hf_channel) &&
                (SV_BT_HFP_RELAY_INVALID_CHANNEL != ctx->ag_channel))
        {
            bt_interface_get_remote_call_status_by_id(ctx->hf_channel);
        }
        else
        {
            bt_interface_get_all_indicator_info_res(at_arg->profile_channel, &ctx->cind_status);
        }
        break;
    }
    case BT_NOTIFY_AG_GET_ALL_REMT_CALLS_INFO_REQ:
    {
        bt_notify_ag_at_arg_t *at_arg = (bt_notify_ag_at_arg_t *)msg->data;
        ctx->remote_calls.calls = &ctx->remote_call;
        ctx->remote_calls.num_call = ctx->has_remote_call ? 1 : 0;
        if (SV_BT_HFP_RELAY_INVALID_CHANNEL != ctx->hf_channel)
        {
            sv_bt_hfp_relay_start_get_clcc();
        }
        else
        {
            bt_interface_remote_call_info_res(at_arg->profile_channel, &ctx->remote_calls);
        }
        break;
    }
    case BT_NOTIFY_AG_GET_LOCAL_PHONE_INFO_REQ:
    {
        bt_notify_ag_at_arg_t *at_arg = (bt_notify_ag_at_arg_t *)msg->data;
        if (SV_BT_HFP_RELAY_INVALID_CHANNEL != ctx->hf_channel)
        {
            bt_interface_get_ph_num_by_id(ctx->hf_channel);
        }
        else
        {
            bt_interface_local_phone_info_res(at_arg->profile_channel, &ctx->local_phone_num);
        }
        break;
    }
    case BT_NOTIFY_AG_EXTERN_AT_CMD_KEY_REQ:
    {
        bt_notify_ag_at_arg_t *at_arg = (bt_notify_ag_at_arg_t *)msg->data;
        if ((SV_BT_HFP_RELAY_INVALID_CHANNEL != ctx->hf_channel) && at_arg->payload_len)
        {
            bt_interface_hfp_set_extern_cmd_by_id(ctx->hf_channel, at_arg->payload, at_arg->payload_len);
            bt_interface_make_call_res(ctx->ag_channel, BTS2_SUCC);
        }
        else
        {
            bt_interface_make_call_res(ctx->ag_channel, BTS2_FAILED);
        }
        break;
    }
    case BT_NOTIFY_AG_BATTERY_UPDATE:
    {
        bt_notify_ag_at_arg_t *at_arg = (bt_notify_ag_at_arg_t *)msg->data;
        if ((SV_BT_HFP_RELAY_INVALID_CHANNEL != ctx->hf_channel) && at_arg->payload_len)
        {
            bt_interface_hf_update_battery_by_id(ctx->hf_channel, at_arg->payload[0]);
        }
        break;
    }
    default:
        break;
    }

    return 0;
}

int sv_bt_hfp_relay_hf_event_handle(sv_bt_hfp_relay_notify_data_t *msg)
{
    switch (msg->event_id)
    {
    case BT_NOTIFY_HF_PROFILE_CONNECTED:
    {
        bt_notify_profile_state_info_t *profile_info = (bt_notify_profile_state_info_t *)msg->data;
        sv_bt_hfp_relay_set_hf_channel(profile_info->profile_channel, &profile_info->mac);
        SV_LOG_INFO("HFP HF connected");
        break;
    }
    case BT_NOTIFY_HF_PROFILE_DISCONNECTED:
    {
        bt_notify_profile_state_info_t *profile_info = (bt_notify_profile_state_info_t *)msg->data;
        sv_bt_hfp_relay_clear_hf_channel(profile_info->profile_channel);
        SV_LOG_INFO("HFP HF disconnected");
        break;
    }
    case BT_NOTIFY_HF_VOICE_RECOG_CAP_UPDATE:
    {
        bt_notify_ag_at_arg_t *data = (bt_notify_ag_at_arg_t *)msg->data;
        s_sv_hfp_relay_ctx.phone_bvra = data->payload[0];
        SV_LOG_INFO("remote device %s voice recognition", data->payload[0] ? "support" : "dont support");
        break;
    }
    case BT_NOTIFY_HF_VOICE_RECOG_STATUS_CHANGE:
    {
        bt_notify_ag_at_arg_t *data = (bt_notify_ag_at_arg_t *)msg->data;
        SV_LOG_INFO("remote device voice recognition status is %s", data->payload[0] ? "on" : "off");
        break;
    }
    case BT_NOTIFY_HF_LOCAL_PHONE_NUMBER:
    {
        bt_notify_ag_at_arg_t *data = (bt_notify_ag_at_arg_t *)msg->data;
        if (data->payload_len)
        {
            sv_bt_hfp_relay_cache_local_phone_num(data->payload, data->payload_len);
            SV_LOG_INFO("the remote phone local number:%s", s_sv_hfp_relay_ctx.local_phone_num.phone_number);
        }
        if (SV_BT_HFP_RELAY_INVALID_CHANNEL != s_sv_hfp_relay_ctx.ag_channel)
        {
            bt_interface_local_phone_info_res(s_sv_hfp_relay_ctx.ag_channel, &s_sv_hfp_relay_ctx.local_phone_num);
        }
        break;
    }
    case BT_NOTIFY_HF_REMOTE_CALL_INFO_IND:
    {
        bt_notify_clcc_ind_t *clcc_info = (bt_notify_clcc_ind_t *)msg->data;
        if (msg->data_len)
        {
            s_sv_hfp_relay_clcc_process_status = SV_BT_HFP_RELAY_CLCC_STATUS_IN_PROGRESS;
            SV_LOG_INFO("the remote phone call info phone_number_type:%d", clcc_info->phone_number_type);
            SV_LOG_INFO("the remote phone call info call_idx:%d", clcc_info->idx);
            SV_LOG_INFO("the remote phone call info call_direction:%d", clcc_info->dir);
            SV_LOG_INFO("the remote phone call info call_status:%d", clcc_info->st);
            SV_LOG_INFO("the remote phone call info call_mode:%d", clcc_info->mode);
            SV_LOG_INFO("the remote phone call info call_mpty:%d", clcc_info->mpty);
            SV_LOG_INFO("the remote phone call info call_number_size:%d", clcc_info->number_size);
            SV_LOG_INFO("the remote phone call info call_number:%s", clcc_info->number);
            sv_bt_hfp_relay_cache_remote_call(clcc_info);
        }
        break;
    }
    case BT_NOTIFY_HF_VOLUME_CHANGE:
    {
        bt_notify_ag_at_arg_t *data = (bt_notify_ag_at_arg_t *)msg->data;
        s_sv_hfp_relay_ctx.phone_vgs = data->payload[0];
        SV_LOG_INFO("the remote phone want to change volume be: %d", data->payload[0]);
        if (SV_BT_HFP_RELAY_INVALID_CHANNEL != s_sv_hfp_relay_ctx.ag_channel)
        {
            bt_interface_spk_vol_change_req(s_sv_hfp_relay_ctx.ag_channel, s_sv_hfp_relay_ctx.phone_vgs);
        }
        break;
    }
    case BT_NOTIFY_HF_CALL_STATUS_UPDATE:
    {
        bt_notify_all_call_status *call_status = (bt_notify_all_call_status *)msg->data;
        sv_bt_hfp_relay_update_cind_from_all_status(call_status);
        if ((0 == call_status->call_status) && (0 == call_status->callsetup_status) && (0 == call_status->callheld_status))
        {
            sv_bt_hfp_relay_reset_cached_call();
        }
        sv_bt_hfp_relay_notify_ag_call_state();
        SV_LOG_INFO("the remote phone call_status: %d", call_status->call_status);
        SV_LOG_INFO("the remote phone callsetup_status: %d", call_status->callsetup_status);
        SV_LOG_INFO("the remote phone callheld_status: %d", call_status->callheld_status);
        break;
    }
    case BT_NOTIFY_HF_INDICATOR_UPDATE:
    {
        bt_notify_cind_ind_t *cind_status = (bt_notify_cind_ind_t *)msg->data;
        HFP_IND_INFO_T ind_info;

        sv_bt_hfp_relay_update_cind_by_indicator(cind_status->type, cind_status->val);
        ind_info.ind_type = cind_status->type;
        ind_info.ind_val = cind_status->val;
        if (SV_BT_HFP_RELAY_INVALID_CHANNEL != s_sv_hfp_relay_ctx.ag_channel)
        {
            bt_interface_indicator_status_changed(s_sv_hfp_relay_ctx.ag_channel, &ind_info);
        }
        SV_LOG_INFO("the remote phone call status type:%d, status: %d", cind_status->type, cind_status->val);
        break;
    }
    case BT_NOTIFY_HF_INBAND_RING_STATUS_CHANGE:
    {
        bt_notify_ag_at_arg_t *data = (bt_notify_ag_at_arg_t *)msg->data;
        s_sv_hfp_relay_ctx.phone_bsir = data->payload[0];
        SV_LOG_INFO("remote device in-band ring status is %s", data->payload[0] ? "on" : "off");
        break;
    }
    case BT_NOTIFY_HF_AT_CMD_CFM:
    {
        bt_notify_at_cmd_cfm_t *at_cmd_cfm = (bt_notify_at_cmd_cfm_t *)msg->data;
        sv_bt_hfp_relay_handle_at_cmd_cfm(at_cmd_cfm->at_cmd_id, at_cmd_cfm->res);
        break;
    }
    default:
        break;
    }

    return 0;
}

#endif /* CFG_BT_VOICE_RELAY */

/* ======================================================================
 * A2DP 音乐转发 (手机 -> 板子(中继) -> 耳机)
 *   依赖 CFG_AV_SHARING: 在 proj.conf 中通过 CONFIG_CFG_AV_SHARING=y 开启。
 *   数据泵由 BT_NOTIFY_A2DP 事件驱动(见 sv_bt_a2dp_event_handler);
 *   使能开关 s_a2dp_relay.enabled 默认关闭, 但在手机(SRC)与耳机(SNK)
 *   都连上后由 sv_bt_a2dp_try_enable_and_trigger() 自动置 1 并触发推流,
 *   实现"连上即传", 无需手动 bt_music_relay start; 该命令仍保留作为手动覆盖/测试。
 * ====================================================================== */
#ifdef CFG_AV_SHARING
#define SV_A2DP_RB_SIZE  (SINK_DATA_LIST_MAX_THRESHOLD * AV_MTU_SIZE)

/* A2DP 转发状态(本文件使用, 按规范用结构体管理) */
typedef struct {
    struct rt_ringbuffer32 rb;          /* 转发数据环形缓冲        */
    uint8_t               *rb_buf;      /* 环形缓冲内存            */
    uint8_t                enabled;     /* 1=转发使能(两端连上自动置位/命令置位) */
    uint8_t                need_trigger;/* 1=源就绪, 待数据达阈值启动 sharing */
} sv_bt_a2dp_relay_t;


L2_NON_RET_BSS_SECT_BEGIN(sv_a2dp_rb)
L2_NON_RET_BSS_SECT(sv_a2dp_rb, static uint8_t s_a2dp_rb_buf[SV_A2DP_RB_SIZE]);
L2_NON_RET_BSS_SECT_END

static sv_bt_a2dp_relay_t  s_a2dp_relay = {
    .enabled      = 0,
    .need_trigger = 0,
    .rb_buf       = s_a2dp_rb_buf,
};
#endif /* CFG_AV_SHARING */

/* ======================================================================
 * BT 协议栈就绪标志
 *   收到 BT_NOTIFY_COMMON_BT_STACK_READY 后置位为 SV_TRUE;
 *   只有就绪后才允许执行扫描等依赖协议栈的 AT 操作,
 *   防止栈未起来就下发命令导致失败。
 * ====================================================================== */
static sv_bool_t  s_bt_stack_ready = 1;
static sv_uint32_t s_scan_count = 0;

/* ======================================================================
 * BT 连接状态 / 信号强度(RSSI) 跟踪
 *   经典(Classic)与 BLE 共用同一份状态, 用 link_type 区分;
 *   连接/断开事件回调中维护, Shell 命令 bt_status 读取并打印。
 * ====================================================================== */
typedef enum {
    SV_BT_LINK_NONE    = 0,  /* 未连接            */
    SV_BT_LINK_CLASSIC = 1,  /* 经典蓝牙已连接    */
    SV_BT_LINK_BLE     = 2   /* BLE 已连接        */
} sv_bt_link_type_t;

typedef struct {
    sv_bt_link_type_t  link_type;     /* 当前连接类型(区分经典/BLE) */
    sv_uint8_t         connected;     /* 1=已连接 0=未连接          */
    sv_uint8_t         addr[6];       /* 对端 MAC                   */
    sv_int8_t          rssi_classic;  /* 经典链路 RSSI(dBm)         */
    sv_int8_t          rssi_ble;      /* BLE 链路 RSSI(dBm)         */
    sv_uint8_t         ble_conn_idx;  /* 当前 BLE 连接索引          */
    sv_uint8_t         rssi_valid;    /* RSSI 是否已获取            */
} sv_bt_status_t;

static sv_bt_status_t s_bt_status = {
    .link_type    = SV_BT_LINK_NONE,
    .connected    = 0,
    .addr         = {0},
    .rssi_classic = -127,
    .rssi_ble     = -127,
    .ble_conn_idx = 0xFF,
    .rssi_valid   = 0
};

/* ======================================================================
 * BT AVRCP 媒体播放状态跟踪
 *   由 AVRCP 事件回调(sv_bt_avrcp_event_handler)维护: 播放状态 / 绝对音量 /
 *   曲目变化 / 播放进度 等; Shell 命令 bt_play/bt_prev/bt_next/bt_set_vol
 *   触发控制后, 对端(手机)回送的事件在此结构体落盘, 供查询与 UI 使用。
 * ====================================================================== */
/* 播放状态枚举 sv_bt_media_status_t (SV_BT_MEDIA_STOPPED/PLAYING/PAUSED)
   定义在 sever_common_bluetooth.h, 与 sv_bt_event_media_status_t.status 配套使用 */

/* 本地音量最大档位(与 bt_rt_device_urc_avrcp.c 中默认 15 保持一致) */
#define SV_BT_LOCAL_VOL_MAX    15U

typedef struct {
    sv_bt_media_status_t play_status;   /* 当前播放状态           */
    sv_uint8_t           abs_volume;    /* 对端绝对音量(0~127)   */
    sv_uint8_t           local_volume;  /* 转换后的本地音量       */
    sv_uint8_t           track_changed; /* 最近一次曲目变化标记   */
    sv_uint32_t          progress_ms;   /* 当前播放进度(ms)       */
} sv_bt_media_t;

static sv_bt_media_t s_bt_media = {
    .play_status   = SV_BT_MEDIA_STOPPED,
    .abs_volume    = 0,
    .local_volume  = 0,
    .track_changed = 0,
    .progress_ms   = 0
};

/* ======================================================================
 * PBAP 电话本 / 通话记录状态跟踪
 *   由 PBAP 事件回调(sv_bt_pbap_event_handler)维护: 连接状态 / 当前操作的
 *   仓储(repos)与电话本(phone_book) / 拉取到的 vcard 条目(环形缓冲)。
 *   Shell 命令 bt_pbap_* 触发连接/拉取后, 对端(手机)回送的 vcard 在此落盘,
 *   供查询与 UI 使用。
 * ====================================================================== */
#ifdef CFG_PBAP_CLT

typedef enum {
    SV_BT_PBAP_ST_DISCONNECTED = 0,  /* 未连接                */
    SV_BT_PBAP_ST_CONNECTED,         /* 已连接                */
    SV_BT_PBAP_ST_SET_PATH,          /* 已发 set_pb, 等待 cfm */
    SV_BT_PBAP_ST_READY,             /* set_pb 完成, 待 pull  */
    SV_BT_PBAP_ST_PULLING            /* 拉取中                */
} sv_bt_pbap_state_t;

/* 单条 vcard 缓存: name/number/time 各多留 1 字节存放 '\0' 终止符
   57x SDK common_bluetooth.h 已定义为 128U, 此处沿用公共定义避免重定义警告 */
#ifndef SV_BT_PBAP_ENTRY_MAX
#define SV_BT_PBAP_ENTRY_MAX  64U
#endif

typedef struct {
    sv_uint8_t  phone_book;            /* PBAP_PB / PBAP_ICH / ...          */
    sv_uint8_t  call_type;             /* missed/received/dialed            */
    sv_uint8_t  is_contact;            /* 1=通讯录(联系人) 0=通话记录       */
    char        name[BT_NOTIFY_PBAP_MAX_VCARD_SIZE + 1];
    char        number[BT_NOTIFY_PBAP_MAX_VCARD_SIZE + 1];
    char        time[BT_NOTIFY_PBAP_MAX_VCARD_SIZE + 1];
} sv_bt_pbap_entry_t;

typedef struct {
    sv_bt_pbap_state_t  state;
    sv_uint8_t          addr[6];       /* 已连 PBAP 对端 MAC                */
    sv_uint8_t          connected;    /* 1=已连接 0=未连接                 */
    sv_uint8_t          pending_repos;     /* set_pb 时暂存的 repos        */
    sv_uint8_t          pending_phonebook; /* set_pb 时暂存的 phone_book    */
    sv_bt_pbap_entry_t  entries[SV_BT_PBAP_ENTRY_MAX];
    sv_uint32_t         entry_cnt;     /* 累计写入条数(环形, 可能 > MAX)    */
    sv_uint32_t         entry_idx;     /* 下一个写入位置                    */
} sv_bt_pbap_t;

static sv_bt_pbap_t s_bt_pbap = {
    .state             = SV_BT_PBAP_ST_DISCONNECTED,
    .addr              = {0},
    .connected         = 0,
    .pending_repos     = 0,
    .pending_phonebook = 0,
    .entries           = {0},
    .entry_cnt         = 0,
    .entry_idx         = 0
};

#endif /* CFG_PBAP_CLT */

/* ======================================================================
 * 已连接设备列表 (连接/断开事件回调中维护, 不区分经典/BLE)
 *   - 连接成功回调里添加条目并打印全部已连设备
 *   - 断开回调里删除条目并打印
 *   - bt_status 命令只是读取并打印的"命令执行者"
 * ====================================================================== */
#define SV_BT_CONN_LIST_MAX  8   /* 同时支持的已连接设备上限 */

typedef struct {
    sv_uint8_t         in_use;       /* 0=空闲 1=已占用            */
    sv_bt_link_type_t  link_type;    /* SV_BT_LINK_CLASSIC / BLE   */
    sv_uint8_t         addr[6];      /* 对端 MAC                   */
    sv_uint8_t         ble_conn_idx; /* BLE 连接索引(classic=0xFF) */
    sv_int8_t          rssi;         /* 最近一次 RSSI(dBm), 缓存   */
    sv_uint8_t         rssi_valid;   /* RSSI 是否已获取            */
} sv_bt_conn_entry_t;

static sv_bt_conn_entry_t s_bt_conn_list[SV_BT_CONN_LIST_MAX] = {0};

/* ======================================================================
 * 角色设备槽位 (Role Device Slots)
 *   仅测试/手动连接场景使用: 在发起连接命令(bt_conn_phone/ear1/ear2)时,
 *   命令本身已携带"手机/耳机"角色语义, 此时把对端 MAC 按角色存入本数组,
 *   与通用连接表 sv_bt_conn_list[] (按空闲槽分配, 顺序不可控) 解耦。
 *   用途: 后续获取电话本(PBAP)/AVRCP 媒体控制等需要"稳定拿到手机 MAC"时,
 *   直接用 sv_bt_get_role_mac(SV_BT_ROLE_PHONE, ...) 取, 无需手敲 MAC。
 *   语义对应: 索引 0=手机, 1=耳机1, 2=耳机2。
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

/* 记录角色设备 MAC(连接命令发起时调用) */
static void sv_bt_set_role_mac(sv_bt_role_t role, const sv_uint8_t mac[6])
{
    if (role >= SV_BT_ROLE_NUM || mac == NULL)
    {
        return;
    }
    s_bt_role_dev[role].in_use = 1;
    memcpy(s_bt_role_dev[role].addr, mac, 6);
    SV_LOG_INFO("BT ROLE[%d] set: %02X:%02X:%02X:%02X:%02X:%02X",
                (int)role, mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

/* 按 MAC 清除命中的角色槽(断开时调用) */
static void sv_bt_clear_role_mac_by_addr(const sv_uint8_t addr[6])
{
    sv_uint32_t i;
    if (addr == NULL)
    {
        return;
    }
    for (i = 0; i < SV_BT_ROLE_NUM; i++)
    {
        if (s_bt_role_dev[i].in_use &&
            memcmp(s_bt_role_dev[i].addr, addr, 6) == 0)
        {
            s_bt_role_dev[i].in_use = 0;
            memset(s_bt_role_dev[i].addr, 0, 6);
            SV_LOG_INFO("BT ROLE[%d] cleared", (int)i);
        }
    }
}

/* 取指定角色的对端 MAC, 成功返回 SV_TRUE */
static sv_bool_t sv_bt_get_role_mac(sv_bt_role_t role, sv_uint8_t mac[6])
{
    if (role >= SV_BT_ROLE_NUM || mac == NULL || !s_bt_role_dev[role].in_use)
    {
        return SV_FALSE;
    }
    memcpy(mac, s_bt_role_dev[role].addr, 6);
    return SV_TRUE;
}

/* 取通话语音链路(AG SCO)的目标 MAC: 单/双耳机场景均只转发给"耳机1(主)"。
 * 优先取 SV_BT_ROLE_EAR1 的角色 MAC; 若该槽未设置(单耳机且未走 bt_conn_ear1 命令),
 * 回退到最近连上的 AG(ctx->ag_mac)。成功写入 mac 并返回 SV_TRUE, 否则 SV_FALSE。 */
static sv_bool_t sv_bt_hfp_relay_get_call_audio_mac(bt_notify_device_mac_t *mac)
{
    sv_uint8_t ear1_mac[6];

    if (mac == NULL)
    {
        return SV_FALSE;
    }

    if (sv_bt_get_role_mac(SV_BT_ROLE_EAR1, ear1_mac))
    {
        memcpy(mac->addr, ear1_mac, sizeof(mac->addr));
        SV_LOG_INFO("CALL audio target = EAR1 %02X:%02X:%02X:%02X:%02X:%02X",
                    ear1_mac[0], ear1_mac[1], ear1_mac[2],
                    ear1_mac[3], ear1_mac[4], ear1_mac[5]);
        return SV_TRUE;
    }

    /* 回退: 单耳机且未设置 EAR1 角色时, 用最近连上的 AG MAC */
    if (s_sv_hfp_relay_ctx.ag_channel != SV_BT_HFP_RELAY_INVALID_CHANNEL)
    {
        memcpy(mac->addr, s_sv_hfp_relay_ctx.ag_mac.addr, sizeof(mac->addr));
        SV_LOG_INFO("CALL audio target = ag_mac(no EAR1 role) %02X:%02X:%02X:%02X:%02X:%02X",
                    mac->addr[0], mac->addr[1], mac->addr[2],
                    mac->addr[3], mac->addr[4], mac->addr[5]);
        return SV_TRUE;
    }

    SV_LOG_INFO("CALL audio target not found (no EAR1 / no AG)");
    return SV_FALSE;
}

/* 添加一条连接记录(已存在同地址则不再添加) */
static void sv_bt_conn_list_add(sv_bt_link_type_t type,
                                const sv_uint8_t addr[6],
                                sv_uint8_t ble_idx)
{
    sv_uint32_t i;

    for (i = 0; i < SV_BT_CONN_LIST_MAX; i++)
    {
        if (s_bt_conn_list[i].in_use &&
            memcmp(s_bt_conn_list[i].addr, addr, 6) == 0)
        {
            return;
        }
    }

    for (i = 0; i < SV_BT_CONN_LIST_MAX; i++)
    {
        if (!s_bt_conn_list[i].in_use)
        {
            s_bt_conn_list[i].in_use       = 1;
            s_bt_conn_list[i].link_type    = type;
            memcpy(s_bt_conn_list[i].addr, addr, 6);
            s_bt_conn_list[i].ble_conn_idx = ble_idx;
            s_bt_conn_list[i].rssi         = -127;
            s_bt_conn_list[i].rssi_valid   = 0;
            return;
        }
    }
}

/* 按 MAC 删除一条连接记录 */
static void sv_bt_conn_list_remove_by_addr(const sv_uint8_t addr[6])
{
    sv_uint32_t i;

    for (i = 0; i < SV_BT_CONN_LIST_MAX; i++)
    {
        if (s_bt_conn_list[i].in_use &&
            memcmp(s_bt_conn_list[i].addr, addr, 6) == 0)
        {
            memset(&s_bt_conn_list[i], 0, sizeof(sv_bt_conn_entry_t));
        }
    }
}

/* 按 BLE 连接索引删除一条连接记录 */
static void sv_bt_conn_list_remove_by_idx(sv_uint8_t conn_idx)
{
    sv_uint32_t i;

    for (i = 0; i < SV_BT_CONN_LIST_MAX; i++)
    {
        if (s_bt_conn_list[i].in_use &&
            s_bt_conn_list[i].link_type == SV_BT_LINK_BLE &&
            s_bt_conn_list[i].ble_conn_idx == conn_idx)
        {
            memset(&s_bt_conn_list[i], 0, sizeof(sv_bt_conn_entry_t));
        }
    }
}

/* 更新某 CLASSIC 连接的 RSSI(按 MAC 匹配) */
static void sv_bt_conn_list_update_rssi_by_addr(const sv_uint8_t addr[6],
                                                sv_int8_t rssi)
{
    sv_uint32_t i;

    for (i = 0; i < SV_BT_CONN_LIST_MAX; i++)
    {
        if (s_bt_conn_list[i].in_use &&
            s_bt_conn_list[i].link_type == SV_BT_LINK_CLASSIC &&
            memcmp(s_bt_conn_list[i].addr, addr, 6) == 0)
        {
            s_bt_conn_list[i].rssi       = rssi;
            s_bt_conn_list[i].rssi_valid = 1;
        }
    }
}

/* 更新某 BLE 连接的 RSSI(按 conn_idx 匹配) */
static void sv_bt_conn_list_update_rssi_by_idx(sv_uint8_t conn_idx,
                                              sv_int8_t rssi)
{
    sv_uint32_t i;

    for (i = 0; i < SV_BT_CONN_LIST_MAX; i++)
    {
        if (s_bt_conn_list[i].in_use &&
            s_bt_conn_list[i].link_type == SV_BT_LINK_BLE &&
            s_bt_conn_list[i].ble_conn_idx == conn_idx)
        {
            s_bt_conn_list[i].rssi       = rssi;
            s_bt_conn_list[i].rssi_valid = 1;
        }
    }
}

/* 打印所有已连接设备 — 连接/断开回调与 bt_status 命令共用 */
static void sv_bt_print_connected_devices(void)
{
    sv_uint32_t i;
    sv_uint32_t cnt = 0;

    SV_LOG_INFO("BT DEVICES: ===== connected =====");
    for (i = 0; i < SV_BT_CONN_LIST_MAX; i++)
    {
        if (!s_bt_conn_list[i].in_use)
        {
            continue;
        }
        cnt++;
        SV_LOG_INFO("  [%u] %02X:%02X:%02X:%02X:%02X:%02X rssi=%s dBm",
                    (unsigned int)cnt,
                    s_bt_conn_list[i].addr[0], s_bt_conn_list[i].addr[1],
                    s_bt_conn_list[i].addr[2], s_bt_conn_list[i].addr[3],
                    s_bt_conn_list[i].addr[4], s_bt_conn_list[i].addr[5],
                    s_bt_conn_list[i].rssi_valid ? "cached" : "n/a");
    }

    if (cnt == 0)
    {
        SV_LOG_INFO("BT DEVICES: none");
    }
    else
    {
        SV_LOG_INFO("BT DEVICES: total=%u", (unsigned int)cnt);
    }
}

/* ======================================================================
 * 扫描结果处理 (直接打印, 原 LCPU 回传 HCPU 的逻辑, 现本地执行)
 * ====================================================================== */

/**
 * @brief 处理扫描结果: 打印设备 MAC + RSSI + 设备名
 */
static void sv_bt_recv_scan_result(const sv_uint8_t *payload, sv_uint32_t payload_len)
{
    if (payload_len < sizeof(sv_bt_scan_result_t))
    {
        SV_LOG_INFO("SCAN_RESULT: invalid payload len=%u", (unsigned int)payload_len);
        return;
    }

    const sv_bt_scan_result_t *r = (const sv_bt_scan_result_t *)payload;

    char name[SV_BT_SCAN_NAME_MAX + 1] = {0};
    if (r->name_len > 0 && r->name_len <= SV_BT_SCAN_NAME_MAX)
    {
        sv_uint32_t copy_len = r->name_len < (sizeof(name) - 1)
                             ? r->name_len : (sizeof(name) - 1);
        for (sv_uint32_t i = 0; i < copy_len; i++)
        {
            name[i] = (char)r->name[i];
        }
    }

    SV_LOG_INFO("SCAN_RESULT: %02X:%02X:%02X:%02X:%02X:%02X type=%u RSSI=%d name=\"%s\"",
                r->addr[0], r->addr[1], r->addr[2],
                r->addr[3], r->addr[4], r->addr[5],
                (unsigned int)r->addr_type,
                (int)r->rssi,
                name);
}

/**
 * @brief 处理扫描完成通知
 */
static void sv_bt_recv_scan_done(void)
{
    SV_LOG_INFO("SCAN_DONE");
}

/* ======================================================================
 * 经典蓝牙 notify 回调 — 处理搜索事件 (原 LCPU 回调, 现直接在 HCPU 执行)
 * ====================================================================== */

/* AVRCP 媒体事件处理: 由 sv_bt_interface_event_handler 在 type==BT_NOTIFY_AVRCP 时调用。
 * 把对端(手机)回送的播放状态/音量/曲目/进度等事件落到 s_bt_media, 并打印日志。 */
static int sv_bt_avrcp_event_handler(uint16_t event_id,
                                     uint8_t *data, uint16_t data_len)
{
    (void)data_len;

    switch (event_id)
    {
    /* AVRCP 控制通道(命令链路)打开完成: 本端发起 AVRCP 连接后底层建链成功 */
    case BT_NOTIFY_AVRCP_OPEN_COMPLETE:
        SV_LOG_INFO("AVRCP OPEN_COMPLETE");
        break;

    /* AVRCP 控制通道关闭完成: 主动/异常断开后底层释放链路 */
    case BT_NOTIFY_AVRCP_CLOSE_COMPLETE:
        SV_LOG_INFO("AVRCP CLOSE_COMPLETE");
        break;

    /* AVRCP 协议(Profile)连接成功: 与手机建立起 AVRCP 业务, 之后才能收到媒体事件 */
    case BT_NOTIFY_AVRCP_PROFILE_CONNECTED:
        SV_LOG_INFO("AVRCP PROFILE_CONNECTED");
        break;

    /* AVRCP 协议断开: 手机退出蓝牙音乐/断开蓝牙时触发 */
    case BT_NOTIFY_AVRCP_PROFILE_DISCONNECTED:
        SV_LOG_INFO("AVRCP PROFILE_DISCONNECTED");
        break;

    /* 播放状态变化: 手机通知 播放/暂停/停止
       data[0] = 状态值(0停止 1播放 2暂停) -> 落到 s_bt_media.play_status */
    case BT_NOTIFY_AVRCP_PLAY_STATUS:
    {
        if (data != NULL)
        {
            sv_uint8_t st = data[0];
            s_bt_media.play_status = (st <= SV_BT_MEDIA_PAUSED)
                                  ? (sv_bt_media_status_t)st : SV_BT_MEDIA_STOPPED;
            const char *desc = (s_bt_media.play_status == SV_BT_MEDIA_PLAYING) ? "PLAYING"
                             : (s_bt_media.play_status == SV_BT_MEDIA_PAUSED)  ? "PAUSED"
                             : "STOPPED";
            SV_LOG_INFO("AVRCP PLAY_STATUS: %s(%u)", desc, (unsigned int)st);
        }
        break;
    }

    /* 绝对音量: 手机推送当前音量(0~127)
       data[0] = 音量值 -> abs_volume, 并换算成本地音量 local_volume */
    case BT_NOTIFY_AVRCP_ABSOLUTE_VOLUME:
    {
        if (data != NULL)
        {
            s_bt_media.abs_volume   = data[0];
            s_bt_media.local_volume = bt_interface_avrcp_abs_vol_2_local_vol(
                                          data[0], (sv_uint8_t)SV_BT_LOCAL_VOL_MAX);
            SV_LOG_INFO("AVRCP ABSOLUTE_VOLUME: abs=%u local=%u",
                        (unsigned int)s_bt_media.abs_volume,
                        (unsigned int)s_bt_media.local_volume);
        }
        break;
    }

    /* 曲目变化: 手机切歌时通知
       data[0] = 变化标记(非0表示曲目已变更) -> s_bt_media.track_changed */
    case BT_NOTIFY_AVRCP_TRACK_CHANGE_STATUS:
    {
        if (data != NULL)
        {
            s_bt_media.track_changed = data[0];
            SV_LOG_INFO("AVRCP TRACK_CHANGE: %u", (unsigned int)data[0]);
        }
        break;
    }

    /* 播放进度(进度条数据源): 手机上报已播毫秒数
       data = uint32_t 指针, 单位 ms -> s_bt_media.progress_ms
       注意: 部分手机仅在切歌/暂停时上报, 播放中不一定持续推, 进度条可能需本地补算 */
    case BT_NOTIFY_AVRCP_SONG_PROGREAS_STATUS:
    {
        if (data != NULL && data_len >= (uint16_t)sizeof(sv_uint32_t))
        {
            s_bt_media.progress_ms = *((sv_uint32_t *)data);
            SV_LOG_INFO("AVRCP PLAY_PROGRESS: %u ms",
                        (unsigned int)s_bt_media.progress_ms);
        }
        break;
    }
#ifdef CFG_AVRCP
    /* 音乐详情(元数据): 歌名 + 歌手
       data = bt_notify_avrcp_music_detail_t*, 仅含 song_name / singer_name
       (标准 AVRCP 不含歌词文本, 也无总时长字段) */
    case BT_NOTIFY_AVRCP_MUSIC_DETAIL_INFO:
    {
        if (data != NULL)
        {
            bt_notify_avrcp_music_detail_t *detail = (bt_notify_avrcp_music_detail_t *)data;
            SV_LOG_INFO("AVRCP MUSIC_DETAIL: song=\"%s\" singer=\"%s\"",
                        detail->detail_info.song_name.song_name,
                        detail->detail_info.singer_name.singer_name);
        }
        break;
    }
#endif

    /* 音量变化注册: 手机侧注册了音量变化通知(用于后续 ABSOLUTE_VOLUME 推送) */
    case BT_NOTIFY_AVRCP_VOLUME_CHANGED_REGISTER:
        SV_LOG_INFO("AVRCP VOLUME_CHANGED_REGISTER (peer registered notify)");
        break;

    default:
        break;
    }

    return 0;
}

#ifdef CFG_PBAP_CLT
/* PBAP 电话本/通话记录事件处理: 由 sv_bt_interface_event_handler 在
 * type==BT_NOTIFY_PBAP 时调用。把对端(手机)回送的连接状态/set_pb 确认/
 * vcard 条目/拉取完成等事件落到 s_bt_pbap, 并打印日志。
 * 注意流程: 连接 -> set_pb(等 SET_PATH_CFM) -> pull_pb(vcard 逐条回送) -> PULL_PB_CMPL */

/* 前向声明: PROFILE_CONNECTED 分支会提前调用, 完整定义见下方 sv_bt_pbap_request_book */
static void sv_bt_pbap_request_book(BTS2E_PBAP_PHONE_REPOSITORY repos, U8 phone_book);

static int sv_bt_pbap_event_handler(uint16_t event_id, uint8_t *data, uint16_t data_len)
{
    (void)data_len;

    switch (event_id)
    {
    case BT_NOTIFY_PBAP_PROFILE_CONNECTED:        /* PBAP 通道已建立(连接成功) */
    {
        bt_notify_profile_state_info_t *st = (bt_notify_profile_state_info_t *)data;
        if (st == NULL)
        {
            break;
        }
        s_bt_pbap.state     = SV_BT_PBAP_ST_CONNECTED;
        s_bt_pbap.connected = 1;
        memcpy(s_bt_pbap.addr, st->mac.addr, 6);
        SV_LOG_INFO("PBAP CONNECTED: %02X:%02X:%02X:%02X:%02X:%02X",
                    st->mac.addr[0], st->mac.addr[1], st->mac.addr[2],
                    st->mac.addr[3], st->mac.addr[4], st->mac.addr[5]);
        /* 仅建立 PBAP 通道, 后续由 bt_pbap_set / bt_pbap_pull 分步操作 */
        break;
    }
    case BT_NOTIFY_PBAP_PROFILE_DISCONNECTED:     /* PBAP 通道已断开 */
    {
        bt_notify_profile_state_info_t *st = (bt_notify_profile_state_info_t *)data;
        s_bt_pbap.state     = SV_BT_PBAP_ST_DISCONNECTED;
        s_bt_pbap.connected = 0;
        if (st != NULL)
        {
            SV_LOG_INFO("PBAP DISCONNECTED: %02X:%02X:%02X:%02X:%02X:%02X res=%u",
                        st->mac.addr[0], st->mac.addr[1], st->mac.addr[2],
                        st->mac.addr[3], st->mac.addr[4], st->mac.addr[5],
                        (unsigned int)st->res);
        }
        else
        {
            SV_LOG_INFO("PBAP DISCONNECTED");
        }
        break;
    }
    case BT_NOTIFY_PBAP_SET_PATH_CFM:             /* set_pb 完成确认, 待手动 pull */
    {
        /* set_pb 完成确认: 置 READY, 由 bt_pbap_pull 命令触发真正的 pull_pb。
         * pull 使用的 repos/phone_book 即本次 set_pb 暂存值(pending)。 */
        s_bt_pbap.state = SV_BT_PBAP_ST_READY;
        SV_LOG_INFO("PBAP SET_PATH_CFM: ready, run 'bt_pbap_pull' to fetch (repos=%u book=%u)",
                    (unsigned int)s_bt_pbap.pending_repos,
                    (unsigned int)s_bt_pbap.pending_phonebook);
        break;
    }
    case BT_NOTIFY_PBAP_VCARD_ITEM_IND:           /* 逐条回送 vcard: 内容可为联系人或通话记录, 由 set_pb 选定的本(phone_book)决定 */
    {
        bt_notify_pbap_vcard_item_t *v = (bt_notify_pbap_vcard_item_t *)data;
        if (v == NULL)
        {
            break;
        }

        sv_bt_pbap_entry_t *e = &s_bt_pbap.entries[s_bt_pbap.entry_idx];
        sv_uint8_t copy_len;

        e->phone_book = v->phone_book;
        e->call_type  = v->vcard_type;

        /* 区分本条是联系人还是通话记录: 以 phone_book 为权威判定
         *   phone_book == PBAP_PB              -> 通讯录(联系人)
         *   其余 PBAP_ICH/OCH/MCH/CCH          -> 通话记录(本本身标明已接/已拨/未接) */
        if (v->phone_book == PBAP_PB)
        {
            e->is_contact = 1U;   /* 通讯录: 主要看 name + number, time 通常无效 */
        }
        else
        {
            e->is_contact = 0U;   /* 通话记录: 带 time, 可按 phone_book 细分为已接/已拨/未接 */
        }


        copy_len = (v->vcard_name_len   > BT_NOTIFY_PBAP_MAX_VCARD_SIZE)
                 ? BT_NOTIFY_PBAP_MAX_VCARD_SIZE : v->vcard_name_len;
        memcpy(e->name, v->vcard_name, copy_len);
        e->name[copy_len] = '\0';

        copy_len = (v->vcard_number_len > BT_NOTIFY_PBAP_MAX_VCARD_SIZE)
                 ? BT_NOTIFY_PBAP_MAX_VCARD_SIZE : v->vcard_number_len;
        memcpy(e->number, v->vcard_number, copy_len);
        e->number[copy_len] = '\0';

        copy_len = (v->vcard_time_len   > BT_NOTIFY_PBAP_MAX_VCARD_SIZE)
                 ? BT_NOTIFY_PBAP_MAX_VCARD_SIZE : v->vcard_time_len;
        memcpy(e->time, v->vcard_time, copy_len);
        e->time[copy_len] = '\0';

        s_bt_pbap.entry_idx = (s_bt_pbap.entry_idx + 1U) % SV_BT_PBAP_ENTRY_MAX;
        s_bt_pbap.entry_cnt++;

        /* 仅缓存, 不逐条打印; 拉取完成后由 PULL_PB_CMPL 一次性打印全部 */
        break;
    }
    case BT_NOTIFY_PBAP_PULL_PB_CMPL:             /* 当前电话本拉取完成 */
    {
        bt_notify_pbap_vcard_item_cmpl_t *cmpl = (bt_notify_pbap_vcard_item_cmpl_t *)data;
        s_bt_pbap.state = SV_BT_PBAP_ST_CONNECTED;

        /* 拉取完成: 一次性打印本次缓存的全部条目 */
        sv_uint32_t print_cnt = (s_bt_pbap.entry_cnt < SV_BT_PBAP_ENTRY_MAX)
                              ? s_bt_pbap.entry_cnt : SV_BT_PBAP_ENTRY_MAX;
        if (cmpl != NULL)
        {
            SV_LOG_INFO("PBAP PULL_PB_CMPL: book=%u res=%u total=%u (print %u cached)",
                        (unsigned int)cmpl->phone_book, (unsigned int)cmpl->res,
                        (unsigned int)s_bt_pbap.entry_cnt, (unsigned int)print_cnt);
        }
        else
        {
            SV_LOG_INFO("PBAP PULL_PB_CMPL: total=%u (print %u cached)",
                        (unsigned int)s_bt_pbap.entry_cnt, (unsigned int)print_cnt);
        }

        sv_uint32_t i;
        for (i = 0; i < print_cnt; i++)
        {
            sv_bt_pbap_entry_t *e = &s_bt_pbap.entries[i];
            SV_LOG_INFO("  [%u] %s book=%u type=%u name=%s num=%s time=%s",
                        (unsigned int)i,
                        (e->is_contact ? "contact" : "calllog"),
                        (unsigned int)e->phone_book, (unsigned int)e->call_type,
                        e->name, e->number, e->time);
        }
        break;
    }
    default:
        break;
    }

    return 0;
}

/* 用 6 字节 MAC 构造 PBAP 连接所需地址(PBAP 接口统一使用 BTS2S_BD_ADDR) */
static void sv_bt_pbap_fill_bd(const sv_uint8_t mac[6], BTS2S_BD_ADDR *bd)
{
    bt_addr_convert_to_bts((bd_addr_t *)mac, bd);
}

/* 发起 PBAP 连接(默认连当前经典连接设备手机, 传 MAC 则覆盖) */
static void sv_bt_pbap_connect(const sv_uint8_t mac[6])
{
    if (!s_bt_stack_ready)
    {
        SV_LOG_INFO("PBAP CONNECT ignored: stack not ready");
        return;
    }
    BTS2S_BD_ADDR bd;
    sv_bt_pbap_fill_bd(mac, &bd);
    SV_LOG_INFO("PBAP CONNECT: %02X:%02X:%02X:%02X:%02X:%02X",
                mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    bt_pbap_client_connect_request(&bd, FALSE);
}

/* 断开 PBAP 连接 */
static void sv_bt_pbap_disconnect(void)
{
    BTS2S_BD_ADDR bd;
    sv_bt_pbap_fill_bd(s_bt_pbap.addr, &bd);
    SV_LOG_INFO("PBAP DISCONNECT: %02X:%02X:%02X:%02X:%02X:%02X",
                s_bt_pbap.addr[0], s_bt_pbap.addr[1], s_bt_pbap.addr[2],
                s_bt_pbap.addr[3], s_bt_pbap.addr[4], s_bt_pbap.addr[5]);
    bt_pbap_client_disconnect(&bd);
}

/* 选定电话本: 发 set_pb(等 SET_PATH_CFM 事件回调置 READY)。
 * 真正的 pull_pb 由 bt_pbap_pull 命令在 READY 态触发(见 sv_bt_pbap_pull)。 */
static void sv_bt_pbap_request_book(BTS2E_PBAP_PHONE_REPOSITORY repos, U8 phone_book)
{
    s_bt_pbap.pending_repos     = (sv_uint8_t)repos;
    s_bt_pbap.pending_phonebook = phone_book;
    s_bt_pbap.state = SV_BT_PBAP_ST_SET_PATH;
    SV_LOG_INFO("PBAP SET_PB: repos=%u book=%u", (unsigned int)repos, (unsigned int)phone_book);
    bt_pbap_client_set_pb(repos, phone_book);
}

/* 触发真正的 pull_pb: 必须在 SET_PATH_CFM 置 READY 之后调用(由 bt_pbap_pull
 * 命令触发)。使用本次 set_pb 暂存的 repos/phone_book。拉取前清空缓存,
 * 使 PULL_PB_CMPL 打印的是"本次"拉取的全部条目。 */
static void sv_bt_pbap_pull(void)
{
    /* 清空上一轮缓存, 本次拉取结果从 0 开始写入 */
    s_bt_pbap.entry_cnt = 0;
    s_bt_pbap.entry_idx = 0;

    s_bt_pbap.state = SV_BT_PBAP_ST_PULLING;
    SV_LOG_INFO("PBAP PULL: repos=%u book=%u",
                (unsigned int)s_bt_pbap.pending_repos,
                (unsigned int)s_bt_pbap.pending_phonebook);
    bt_pbap_client_pull_pb((BTS2E_PBAP_PHONE_REPOSITORY)s_bt_pbap.pending_repos,
                           (U8)s_bt_pbap.pending_phonebook, (U16)0xFFFF);
}

#endif /* CFG_PBAP_CLT */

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
static int sv_bt_common_event_handler(uint16_t event_id,
                                      uint8_t *data, uint16_t data_len)
{
    switch (event_id)
    {
    /* 协议栈就绪: 置位 s_bt_stack_ready 标志 */
    case BT_NOTIFY_COMMON_BT_STACK_READY:
    {
        s_bt_stack_ready = SV_TRUE;
        SV_LOG_INFO("BT STACK_READY");
        break;
    }

    /* 协议栈关闭完成: 清除 s_bt_stack_ready 标志 */
    case BT_NOTIFY_COMMON_CLOSE_COMPLETE:
    {
        s_bt_stack_ready = SV_FALSE;
        SV_LOG_INFO("BT STACK_CLOSED");
        break;
    }

    /* 设备发现指示: 解析远端 mac/rssi/名称, 通过 sv_bt_recv_scan_result() 上报 */
    case BT_NOTIFY_COMMON_DISCOVER_IND:
    {
        bt_notify_remote_device_info_t *info = (bt_notify_remote_device_info_t *)data;
        if (info == NULL)
        {
            break;
        }

        sv_bt_scan_result_t result;
        memset(&result, 0, sizeof(result));
        memcpy(result.addr, info->mac.addr, 6);
        result.addr_type = 0; /* classic BT addr */
        result.rssi      = (sv_int8_t)info->rssi;

        sv_uint32_t name_len = 0;
        while (name_len < SV_BT_SCAN_NAME_MAX && info->bt_name[name_len] != '\0')
        {
            name_len++;
        }
        if (name_len > 0)
        {
            memcpy(result.name, info->bt_name, name_len);
            result.name_len = (sv_uint8_t)name_len;
        }
        else
        {
            result.name_len = 0;
        }

        s_scan_count++;

        SV_LOG_INFO("BT INQ[%u]: %02X:%02X:%02X:%02X:%02X:%02X RSSI=%d name=\"%.*s\"",
                    (unsigned int)s_scan_count,
                    info->mac.addr[0], info->mac.addr[1],
                    info->mac.addr[2], info->mac.addr[3],
                    info->mac.addr[4], info->mac.addr[5],
                    (int)info->rssi, (int)name_len,
                    info->bt_name);

        sv_bt_recv_scan_result((const sv_uint8_t *)&result, sizeof(result));
        break;
    }

    /* 搜索完成: 通过 sv_bt_recv_scan_done() 通知上层 */
    case BT_NOTIFY_COMMON_INQUIRY_CMP:
    {
        SV_LOG_INFO("BT INQ_FINISHED");
        sv_bt_recv_scan_done();
        break;
    }

    /* 本机名称查询回包: 限长拷贝并打印, 防止越界 */
    case BT_NOTIFY_COMMON_LOCAL_NAME_RSP:
    {
        if (data != NULL && data_len > 0)
        {
            /* data 为 BTS2S_DEV_NAME (定长字符串), 限长拷贝并强制补 \0, 防止越界 */
            char name_buf[256] = {0};
            sv_uint32_t copy_len = (data_len < (sizeof(name_buf) - 1))
                                 ? data_len : (sizeof(name_buf) - 1);
            memcpy(name_buf, data, copy_len);
            name_buf[copy_len] = '\0';
            SV_LOG_INFO("BT LOCAL_NAME: \"%s\"", name_buf);
        }
        else
        {
            SV_LOG_INFO("BT LOCAL_NAME: (empty)");
        }
        break;
    }

    /* 本机地址查询回包: 6 字节经典蓝牙地址 */
    case BT_NOTIFY_COMMON_LOCAL_ADDR_RSP:
    {
        if (data != NULL && data_len >= 6)
        {
            /* data 为 bt_addr_convert 转换后的 6 字节地址, 与 info->mac.addr 同格式 */
            SV_LOG_INFO("BT LOCAL_ADDR: %02X:%02X:%02X:%02X:%02X:%02X",
                        data[0], data[1], data[2],
                        data[3], data[4], data[5]);
        }
        else
        {
            SV_LOG_INFO("BT LOCAL_ADDR: (empty)");
        }
        break;
    }

    /* ACL 连接成功: 维护 s_bt_status 与连接表 sv_bt_conn_list_add() */
    case BT_NOTIFY_COMMON_ACL_CONNECTED:
    {
        bt_notify_device_acl_conn_info_t *acl_info = (bt_notify_device_acl_conn_info_t *)data;
        if (acl_info == NULL)
        {
            break;
        }

        s_bt_status.link_type    = SV_BT_LINK_CLASSIC;
        s_bt_status.connected    = 1;
        memcpy(s_bt_status.addr, acl_info->mac.addr, 6);
        s_bt_status.ble_conn_idx = 0xFF;
        s_bt_status.rssi_valid   = 0;
        SV_LOG_INFO("CLASSIC CONNECTED: %02X:%02X:%02X:%02X:%02X:%02X",
                    acl_info->mac.addr[0], acl_info->mac.addr[1],
                    acl_info->mac.addr[2], acl_info->mac.addr[3],
                    acl_info->mac.addr[4], acl_info->mac.addr[5]);
        sv_bt_conn_list_add(SV_BT_LINK_CLASSIC, acl_info->mac.addr, 0xFF);
        sv_bt_print_connected_devices();
        break;
    }

    /* ACL 断开: 清理 s_bt_status 与连接表 sv_bt_conn_list_remove_by_addr() */
    case BT_NOTIFY_COMMON_ACL_DISCONNECTED:
    {
        bt_notify_device_base_info_t *device_info = (bt_notify_device_base_info_t *)data;
        if (device_info == NULL)
        {
            break;
        }

        /* 仅当断开的是当前记录的设备时, 才清状态 */
        if (memcmp(s_bt_status.addr, device_info->mac.addr, 6) == 0)
        {
            s_bt_status.link_type = SV_BT_LINK_NONE;
            s_bt_status.connected = 0;
            memset(s_bt_status.addr, 0, 6);
            s_bt_status.rssi_valid = 0;
        }
        SV_LOG_INFO("CLASSIC DISCONNECTED: %02X:%02X:%02X:%02X:%02X:%02X",
                    device_info->mac.addr[0], device_info->mac.addr[1],
                    device_info->mac.addr[2], device_info->mac.addr[3],
                    device_info->mac.addr[4], device_info->mac.addr[5]);
        sv_bt_conn_list_remove_by_addr(device_info->mac.addr);
        sv_bt_clear_role_mac_by_addr(device_info->mac.addr);
        sv_bt_print_connected_devices();
        break;
    }

    /* 本地 RSSI 查询回包: 更新 s_bt_status.rssi_classic 与连接表 RSSI */
    case BT_NOTIFY_COMMON_LOCAL_RSSI_RSP:
    {
        if (data != NULL && data_len > 0)
        {
            s_bt_status.rssi_classic = (sv_int8_t)data[0];
            s_bt_status.rssi_valid   = 1;
            SV_LOG_INFO("CLASSIC RSSI: rssi=%d dBm", (int)((sv_int8_t)data[0]));
            sv_bt_conn_list_update_rssi_by_addr(s_bt_status.addr, (sv_int8_t)data[0]);
        }
        break;
    }

    /* SCO(通话语音)链路事件: 对讲态走 intercom, 否则走手机转发 */
#ifdef CFG_BT_VOICE_RELAY
    case BT_NOTIFY_COMMON_SCO_CONNECTED:
    {
        bt_notify_device_sco_info_t *sco_info = (bt_notify_device_sco_info_t *)data;
        if (s_intercom.state == SV_BT_INTERCOM_ACTIVE)
        {
            sv_bt_intercom_handle_sco_event(event_id, sco_info);
        }
        else
        {
            sv_bt_hfp_relay_handle_sco_event(event_id, sco_info);
        }
        break;
    }
    case BT_NOTIFY_COMMON_SCO_DISCONNECTED:
    {
        bt_notify_device_sco_info_t *sco_info = (bt_notify_device_sco_info_t *)data;
        if (s_intercom.state == SV_BT_INTERCOM_ACTIVE)
        {
            sv_bt_intercom_handle_sco_event(event_id, sco_info);
        }
        else
        {
            sv_bt_hfp_relay_handle_sco_event(event_id, sco_info);
        }
        break;
    }
#endif

    default:
        break;
    }

    return 0;
}

#ifdef CFG_AV_SHARING
/* A2DP 转发事件处理: 由 sv_bt_interface_event_handler 在 type==BT_NOTIFY_A2DP 时调用。
 * 移植自 example/bt/a2dp_sharing, 事件驱动的数据泵式转发:
 *   - 手机(SRC)音源数据在 DATA_IND 累积到环形缓冲, 达阈值且源在播时启动 bt_avsrc_sharing()
 *   - 连接/断开/启停事件负责触发或挂起源流、复位缓冲
 * 使能开关 s_a2dp_relay.enabled 由 sv_bt_a2dp_try_enable_and_trigger()
 * 在两端(手机SRC + 耳机SNK)都连上时自动置位, bt_music_relay start 仍可手动置位。 */

/* 两端(手机SRC + 耳机SNK)都已连上时, 自动使能 A2DP 转发并触发推流。
 * 由 BT_NOTIFY_A2DP_PROFILE_CONNECTED 的 SRC/SNK 分支调用, 无论手机先连还是
 * 耳机先连, 两端齐了即自动开启, 免去手动 bt_music_relay start。
 * 注意: enabled 置 1 仅代表允许转发, 真正出声还需手机侧开始播放(START_IND)。 */

static void sv_bt_a2dp_try_enable_and_trigger(void)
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
        s_a2dp_relay.enabled = 1;
        SV_LOG_INFO("A2DP relay auto-enabled (phone + earphone both connected)");
        /* 两端就绪后, 若手机音源尚未推流则触发 START, 让数据进入转发泵 */
        for (c = 0; c < MAX_CONNS; c++)
        {
            if (inst->con[c].st == avconned_open && inst->con[c].cfg == AV_AUDIO_SRC)
            {
                if (bt_av_get_src_streaming_number() == 0)
                {
                    s_a2dp_relay.need_trigger = 1;
                }
                bt_av_start_stream(c);
            }
        }
    }
}

static int sv_bt_a2dp_event_handler(uint16_t event_id, uint8_t *data, uint16_t data_len)
{
    (void)data_len;

    switch (event_id)
    {
    case BT_NOTIFY_A2DP_PROFILE_CONNECTED:
    {
        bt_notify_profile_state_info_t *info = (bt_notify_profile_state_info_t *)data;
        if (info == NULL)
        {
            break;
        }
        if (info->res != BTS2_SUCC)
        {
            SV_LOG_INFO("A2DP connect error!");
            break;
        }
        if (info->profile_role == AV_AUDIO_SRC)            /* 本板作为音源端(SOURCE), 推流给远端接收设备(通常是耳机) */
        {
            SV_LOG_INFO("A2DP source(earphone) connected");
            uint8_t c;
            uint8_t should_trigger = 0;
            bts2s_av_inst_data *inst = bt_av_get_inst_data();
            /* 若耳机(SNK)已在播放, 则本端 SOURCE 需触发推流 */
            for (c = 0; c < MAX_CONNS; c++)
            {
                if (inst->con[c].st == avconned_streaming && inst->con[c].cfg == AV_AUDIO_SNK)
                {
                    should_trigger = 1;
                    break;
                }
            }
            if (should_trigger && s_a2dp_relay.enabled)
            {
                for (c = 0; c < MAX_CONNS; c++)
                {
                    if (inst->con[c].st == avconned_open && inst->con[c].cfg == AV_AUDIO_SRC)
                    {
                        if (bt_av_get_src_streaming_number() == 0)
                            s_a2dp_relay.need_trigger = 1;
                        bt_av_start_stream(c);
                    }
                }
            }
            sv_bt_a2dp_try_enable_and_trigger();   /* 两端齐了自动使能+触发推流 */
        }
        else if (info->profile_role == AV_AUDIO_SNK)       /* 本板作为接收端(SINK), 接收远端音源推送(通常是手机) */
        {
            SV_LOG_INFO("A2DP sink(phone) connected");
            /* 连接时即记录手机角色槽: 媒体控制(AVRCP 播放/暂停/上下曲)据此锁定手机,
             * 断开时由 sv_bt_clear_role_mac_by_addr 清除有效标志。 */
            sv_bt_set_role_mac(SV_BT_ROLE_PHONE, info->mac.addr);
            sv_bt_a2dp_try_enable_and_trigger();   /* 两端齐了自动使能+触发推流 */
        }
        break;
    }

    case BT_NOTIFY_A2DP_PROFILE_DISCONNECTED:
    {
        bt_notify_profile_state_info_t *info = (bt_notify_profile_state_info_t *)data;
        if (info == NULL)
        {
            break;
        }
        bts2s_av_inst_data *inst = bt_av_get_inst_data();
        if (info->profile_role == AV_AUDIO_SRC)
        {
            SV_LOG_INFO("A2DP source(phone) disconnected");
            if (bt_av_get_src_streaming_number() == 0)
            {
                rt_ringbuffer32_reset(&s_a2dp_relay.rb);
            }
        }
        else if (info->profile_role == AV_AUDIO_SNK)
        {
            SV_LOG_INFO("A2DP sink(earphone) disconnected");
            uint8_t c;
            for (c = 0; c < MAX_CONNS; c++)
            {
                if (inst->con[c].st == avconned_streaming && inst->con[c].cfg == AV_AUDIO_SRC)
                {
                    bt_av_suspend_stream(c);
                }
            }
        }
        break;
    }

    case BT_NOTIFY_A2DP_START_IND:
    {
        uint8_t c;
        bts2s_av_inst_data *inst = bt_av_get_inst_data();
        if (s_a2dp_relay.enabled)
        {
            for (c = 0; c < MAX_CONNS; c++)
            {
                if (inst->con[c].st == avconned_open && inst->con[c].cfg == AV_AUDIO_SRC)
                {
                    if (bt_av_get_src_streaming_number() == 0)
                        s_a2dp_relay.need_trigger = 1;
                    bt_av_start_stream(c);
                }
            }
        }
        break;
    }

    case BT_NOTIFY_A2DP_SUSPEND_IND:
    {
        uint8_t c;
        bts2s_av_inst_data *inst = bt_av_get_inst_data();
        for (c = 0; c < MAX_CONNS; c++)
        {
            if (inst->con[c].st == avconned_streaming && inst->con[c].cfg == AV_AUDIO_SRC)
            {
                bt_av_suspend_stream(c);
                break;
            }
        }
        break;
    }

    case BT_NOTIFY_A2DP_DATA_IND:
    {
        bt_notify_a2dp_data_t *media = (bt_notify_a2dp_data_t *)data;
        if (media == NULL)
        {
            break;
        }
        if (bt_av_get_src_streaming_number() > 0 && s_a2dp_relay.enabled)
        {
            if (s_a2dp_relay.need_trigger == 1 &&
                rt_ringbuffer32_data_len(&s_a2dp_relay.rb) >= AV_MTU_SIZE * SINK_DATA_LIST_START_THRESHOLD &&
                (bt_av_get_src_streaming_number() == bt_av_get_src_connected_number()))
            {
                s_a2dp_relay.need_trigger = 0;
                SV_LOG_INFO("A2DP relay data start...");
                bt_avsrc_sharing(&s_a2dp_relay.rb);
            }
            if (rt_ringbuffer32_space_len(&s_a2dp_relay.rb) < media->data_length + 2)
            {
                SV_LOG_INFO("A2DP relay buffer overflow");
            }
            else
            {
                uint16_t pkt_len = media->data_length;
                rt_ringbuffer32_put(&s_a2dp_relay.rb, (uint8_t *)&pkt_len, sizeof(pkt_len));
                rt_size_t len = rt_ringbuffer32_put(&s_a2dp_relay.rb, media->data, media->data_length);
                if (len != media->data_length)
                {
                    SV_LOG_INFO("A2DP relay ringbuffer error...");
                }
            }
        }
        else
        {
            static uint16_t dbg = 0;
            if (dbg++ % 2000 == 0)
                SV_LOG_INFO("A2DP relay wait start (enabled=%u)", (unsigned int)s_a2dp_relay.enabled);
        }
        bfree(media->data);
        break;
    }

    default:
        break;
    }

    return 0;
}

/**
 * @brief [集成] 通话挂断(SCO 断开)后恢复 A2DP 双 SNK 音乐转发 —— 电话后自恢复功能
 * @note  本函数为"电话后自恢复"需求独立集成, 仅由
 *        sv_bt_hfp_relay_handle_sco_event() 的 BT_NOTIFY_COMMON_SCO_DISCONNECTED
 *        分支调用, 负责在电话挂断后自动把被挂起的 A2DP 转发恢复回来。
 *
 *        问题背景: 双 SNK(AV sharing)场景下, 通话期间源流被协议栈挂起;
 *        挂断后 BT_NOTIFY_A2DP_START_IND 中的 need_trigger 判断可能因 streaming
 *        计数未正确归零而归假, 导致转发泵 bt_avsrc_sharing 不重启, 两路耳机均无音乐。
 *
 *        本函数处理策略:
 *          1. 重启所有处于 open(被挂起)状态、却未在推流的源流, 让数据重新流入环形缓冲;
 *          2. 无条件置 need_trigger=1, 绕过 START_IND 中
 *             bt_av_get_src_streaming_number()==0 的异常判断;
 *          3. 若环形缓冲已积累足够数据且源流已全部就绪, 立即兜底启动 sharing,
 *             不等下一段新数据, 尽快恢复双 SNK 播放。
 */
void sv_bt_a2dp_relay_resume_after_call(void)
{
    uint8_t            c;
    bts2s_av_inst_data *inst;

    if (s_a2dp_relay.enabled == 0)
    {
        return;
    }

    inst = bt_av_get_inst_data();

    /* 重启处于 open(被挂起)状态但未在推流的源流, 让数据重新流入环形缓冲 */
    for (c = 0; c < MAX_CONNS; c++)
    {
        if (inst->con[c].cfg == AV_AUDIO_SRC && inst->con[c].st == avconned_open)
        {
            bt_av_start_stream(c);
        }
    }

    /* 无条件置位, 绕过 START_IND 中 streaming 计数异常导致的 ==0 判断失效 */
    s_a2dp_relay.need_trigger = 1;

    SV_LOG_INFO("A2DP relay resume after call: streaming=%u connected=%u need_trigger=%u rb=%u",
                (unsigned int)bt_av_get_src_streaming_number(),
                (unsigned int)bt_av_get_src_connected_number(),
                (unsigned int)s_a2dp_relay.need_trigger,
                (unsigned int)rt_ringbuffer32_data_len(&s_a2dp_relay.rb));

    /* 兜底: 若环形缓冲已积累足够数据且源流已齐, 立即启动 sharing 恢复双 SNK, 不等新数据 */
    if (s_a2dp_relay.need_trigger == 1 &&
        bt_av_get_src_streaming_number() > 0 &&
        rt_ringbuffer32_data_len(&s_a2dp_relay.rb) >= AV_MTU_SIZE * SINK_DATA_LIST_START_THRESHOLD &&
        bt_av_get_src_streaming_number() == bt_av_get_src_connected_number())
    {
        s_a2dp_relay.need_trigger = 0;
        SV_LOG_INFO("A2DP relay resume sharing start...");
        bt_avsrc_sharing(&s_a2dp_relay.rb);
    }
}
#endif /* CFG_AV_SHARING */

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
static int sv_bt_interface_event_handler(uint16_t type, uint16_t event_id,
                                         uint8_t *data, uint16_t data_len)
{
    /* AVRCP 媒体事件单独分发, 与 BT_NOTIFY_COMMON 解耦 */
    if (type == BT_NOTIFY_AVRCP)
    {
        return sv_bt_avrcp_event_handler(event_id, data, data_len);
    }

    /* PBAP 电话本/通话记录事件分发 */
    if (type == BT_NOTIFY_PBAP)
    {
        return sv_bt_pbap_event_handler(event_id, data, data_len);
    }

    /* A2DP 音乐转发事件分发(手机->耳机) */
    if (type == BT_NOTIFY_A2DP)
    {
#ifdef CFG_AV_SHARING
        return sv_bt_a2dp_event_handler(event_id, data, data_len);
#else
        return 0;
#endif
    }

    /* COMMON 通用事件分发 */
    if (type == BT_NOTIFY_COMMON)
    {
        return sv_bt_common_event_handler(event_id, data, data_len);
    }

    /* HFP 通话转发事件分发(手机HF <-> 耳机AG) */
#ifdef CFG_BT_VOICE_RELAY
    if (type == BT_NOTIFY_HFP_HF)
    {
        if (s_intercom.state == SV_BT_INTERCOM_ACTIVE)
        {
            /* 对讲进行中不响应手机来电, 避免手机 SCO 与对讲抢占 */
            SV_LOG_INFO("INTERCOM: ignore phone HF event (intercom active)");
            return 0;
        }
        sv_bt_hfp_relay_notify_data_t msg;
        msg.type     = type;
        msg.event_id = event_id;
        msg.data_len = data_len;
        msg.data     = data;
        return sv_bt_hfp_relay_hf_event_handle(&msg);
    }
    else if (type == BT_NOTIFY_HFP_AG)
    {
        sv_bt_hfp_relay_notify_data_t msg;
        msg.type     = type;
        msg.event_id = event_id;
        msg.data_len = data_len;
        msg.data     = data;
        return sv_bt_hfp_relay_ag_event_handle(&msg);
    }
#endif

    /* 其余大类暂不处理 */
    return 0;
}

/* ======================================================================
 * BLE 事件回调 — 通过 BLE_EVENT_REGISTER 订阅, 处理连接/断开/RSSI
 * ====================================================================== */

/**
 * @brief BLE 设备事件回调 — 维护 BLE 连接状态与 RSSI
 */
static int sv_ble_event_handler(uint16_t event_id, uint8_t *data,
                                uint16_t len, uint32_t context)
{
    (void)len;
    (void)context;

    switch (event_id)
    {
    case BLE_GAP_CONNECTED_IND:
    {
        ble_gap_connect_ind_t *ind = (ble_gap_connect_ind_t *)data;
        if (ind == NULL)
        {
            break;
        }

        s_bt_status.link_type    = SV_BT_LINK_BLE;
        s_bt_status.connected    = 1;
        memcpy(s_bt_status.addr, ind->peer_addr.addr, 6);
        s_bt_status.ble_conn_idx = ind->conn_idx;
        s_bt_status.rssi_valid   = 0;
        SV_LOG_INFO("BLE CONNECTED: idx=%u %02X:%02X:%02X:%02X:%02X:%02X",
                    (unsigned int)ind->conn_idx,
                    ind->peer_addr.addr[0], ind->peer_addr.addr[1],
                    ind->peer_addr.addr[2], ind->peer_addr.addr[3],
                    ind->peer_addr.addr[4], ind->peer_addr.addr[5]);
        sv_bt_conn_list_add(SV_BT_LINK_BLE, ind->peer_addr.addr, ind->conn_idx);
        sv_bt_print_connected_devices();
        break;
    }

    case BLE_GAP_DISCONNECTED_IND:
    {
        ble_gap_disconnected_ind_t *ind = (ble_gap_disconnected_ind_t *)data;
        if (ind == NULL)
        {
            break;
        }

        /* 仅当断开的是当前记录的连接时, 才清状态 */
        if (ind->conn_idx == s_bt_status.ble_conn_idx)
        {
            s_bt_status.link_type    = SV_BT_LINK_NONE;
            s_bt_status.connected    = 0;
            memset(s_bt_status.addr, 0, 6);
            s_bt_status.ble_conn_idx = 0xFF;
            s_bt_status.rssi_valid   = 0;
        }
        SV_LOG_INFO("BLE DISCONNECTED: idx=%u reason=%u",
                    (unsigned int)ind->conn_idx, (unsigned int)ind->reason);
        sv_bt_conn_list_remove_by_idx(ind->conn_idx);
        sv_bt_print_connected_devices();
        break;
    }

    case BLE_GAP_REMOTE_RSSI_IND:
    {
        ble_gap_remote_rssi_ind_t *ind = (ble_gap_remote_rssi_ind_t *)data;
        if (ind == NULL)
        {
            break;
        }

        /* 仅更新当前 BLE 连接的 RSSI */
        if (ind->conn_idx == s_bt_status.ble_conn_idx)
        {
            s_bt_status.rssi_ble   = ind->rssi;
            s_bt_status.rssi_valid = 1;
        }
        SV_LOG_INFO("BLE RSSI: idx=%u rssi=%d dBm",
                    (unsigned int)ind->conn_idx, (int)ind->rssi);
        sv_bt_conn_list_update_rssi_by_idx(ind->conn_idx, ind->rssi);
        break;
    }

    default:
        break;
    }

    return 0;
}

/* 订阅 BLE GAP 事件(连接/断开/RSSI), 用于在 HCPU 维护 BLE 连接状态 */
//BLE_EVENT_REGISTER(sv_ble_event_handler, 0);

/* ======================================================================
 * 公共扫描触发接口 (UI 调用, 直接在 HCPU 驱动 BT)
 * ====================================================================== */

/**
 * @brief 开始 BT 扫描 — 直接调用 bt_interface 底层 API
 */
void sv_bt_send_scan_start(void)
{
    if (!s_bt_stack_ready)
    {
        SV_LOG_INFO("BT SCAN_START ignored: stack not ready");
        return;
    }

    SV_LOG_INFO("BT SCAN_START, starting BT inquiry...");
    bt_start_inquiry_ex_t para;  
    para.max_rsp = 10;            // 最多扫描10个设备
    para.max_timeout = 30;        // 30秒超时
    para.dev_cls_mask = 0;        // 0 = 扫描所有设备类型（不限制）
    
    
    bt_interface_start_inquiry_ex(&para);
}

/**
 * @brief 停止 BT 扫描 — 直接调用 bt_interface 底层 API
 */
void sv_bt_send_scan_stop(void)
{
    if (!s_bt_stack_ready)
    {
        SV_LOG_INFO("BT SCAN_STOP ignored: stack not ready");
        return;
    }

    SV_LOG_INFO("BT SCAN_STOP (total=%u), stopping BT inquiry...",
                (unsigned int)s_scan_count);
    s_scan_count = 0;
    bt_interface_stop_inquiry();
}

/* ======================================================================
 * 初始化
 * ====================================================================== */

/**
 * @brief 初始化 BT 事件模块 — 打开经典蓝牙并注册 notify 回调 (无 IPC, 无独立线程)
 */
void sv_bt_event_init(void)
{
    /* 先注册回调, 保证不漏掉 READY 事件 */
    bt_interface_register_bt_event_notify_callback(sv_bt_interface_event_handler);

#ifdef CFG_AV_SHARING
    rt_ringbuffer32_init(&s_a2dp_relay.rb, s_a2dp_relay.rb_buf, SV_A2DP_RB_SIZE);
#endif

#ifdef CFG_BT_VOICE_RELAY
    sv_bt_hfp_relay_mgr_init();   /* HFP 通话语音转发上下文初始化 */
#endif

    sifli_ble_enable();   /* SiFli 原厂 BLE 控制器启用  会负责启动 LCPU，避免重复 RF 校准。 */

    SV_LOG_INFO("BT event module initialized (BT stack on HCPU, no IPC)");
}

/* ======================================================================
 * Shell 测试命令 (仅测试用)
 *   串口终端输入:
 *     bt_scan_start  -> 触发 sv_bt_send_scan_start()
 *     bt_scan_stop   -> 触发 sv_bt_send_scan_stop()
 * ====================================================================== */
#ifdef RT_USING_FINSH

static int cmd_bt_scan_start(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    SV_LOG_INFO("SHELL: bt_scan_start invoked");
    sv_bt_send_scan_start();
    return 0;
}

static int cmd_bt_scan_stop(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    SV_LOG_INFO("SHELL: bt_scan_stop invoked");
    sv_bt_send_scan_stop();
    return 0;
}

static int cmd_bt_get_name(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    /* 读取本地名需经 BTS2 协议栈, 栈未就绪不能调 */
    if (!s_bt_stack_ready)
    {
        SV_LOG_INFO("BT GET_NAME ignored: stack not ready");
        return 0;
    }

    SV_LOG_INFO("SHELL: bt_get_name invoked");
    /* 异步: 名字会在 BT_NOTIFY_COMMON_LOCAL_NAME_RSP 事件中打印 */
    bt_interface_rd_local_name();
    return 0;
}

static int cmd_bt_get_addr(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    /* 读取本地 MAC 需经 BTS2 协议栈, 栈未就绪不能调 */
    if (!s_bt_stack_ready)
    {
        SV_LOG_INFO("BT GET_ADDR ignored: stack not ready");
        return 0;
    }

    SV_LOG_INFO("SHELL: bt_get_addr invoked");
    /* 异步: 地址会在 BT_NOTIFY_COMMON_LOCAL_ADDR_RSP 事件中打印 */
    bt_interface_rd_local_bd_addr();
    return 0;
}

static int cmd_bt_status(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    /* shell 只是命令执行者: 调用事件层打印函数列出所有已连设备 */
    sv_bt_print_connected_devices();

    /* 逐条触发 RSSI 刷新(真实值由 RSSI 事件回调打印) */
    sv_uint32_t i;
    for (i = 0; i < SV_BT_CONN_LIST_MAX; i++)
    {
        if (!s_bt_conn_list[i].in_use)
        {
            continue;
        }
        if (s_bt_conn_list[i].link_type == SV_BT_LINK_CLASSIC)
        {
            bt_interface_rd_local_rssi((unsigned char *)s_bt_conn_list[i].addr);
        }
        else
        {
            ble_gap_get_rssi_t rssi_req = { .conn_idx = s_bt_conn_list[i].ble_conn_idx };
            ble_gap_get_remote_rssi(&rssi_req);
        }
    }

    return 0;
}

static int cmd_bt_rssi(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    if (!s_bt_stack_ready)
    {
        SV_LOG_INFO("BT RSSI ignored: stack not ready");
        return 0;
    }

    if (s_bt_status.link_type != SV_BT_LINK_CLASSIC || !s_bt_status.connected)
    {
        SV_LOG_INFO("BT RSSI: no classic connection, cached=%d dBm",
                    (int)s_bt_status.rssi_classic);
        return 0;
    }

    SV_LOG_INFO("BT RSSI(classic, cached)=%d dBm (refreshing...)",
                (int)s_bt_status.rssi_classic);
    /* 异步: 真实值会在 BT_NOTIFY_COMMON_LOCAL_RSSI_RSP 事件中打印 */
    bt_interface_rd_local_rssi((unsigned char *)s_bt_status.addr);
    return 0;
}

static int cmd_ble_rssi(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    if (s_bt_status.link_type != SV_BT_LINK_BLE || !s_bt_status.connected)
    {
        SV_LOG_INFO("BLE RSSI: no ble connection, cached=%d dBm",
                    (int)s_bt_status.rssi_ble);
        return 0;
    }

    SV_LOG_INFO("BLE RSSI(ble, cached)=%d dBm (refreshing...)",
                (int)s_bt_status.rssi_ble);
    /* 异步: 真实值会在 BLE_GAP_REMOTE_RSSI_IND 事件中打印 */
    ble_gap_get_rssi_t rssi_req = { .conn_idx = s_bt_status.ble_conn_idx };
    ble_gap_get_remote_rssi(&rssi_req);
    return 0;
}

/* ======================================================================
 * 连接命令: 手机 / 耳机1 / 耳机2 (仅测试用)
 *   bt_conn_phone <mac12>  -> 板子作 Sink/HF, 连手机   (conn_ext)
 *   bt_conn_ear1  <mac12> -> 板子作 Source/AG, 连耳机1 (conn_to_source_ext)
 *   bt_conn_ear2  <mac12> -> 板子作 Source/AG, 连耳机2 (conn_to_source_ext)
 *   mac12 例: 112233445566 (12 位 hex, 支持 : - 分隔)
 * ====================================================================== */

/* MAC 字符串解析上下文(本文件使用, 按规范用结构体管理) */
typedef struct
{
    char  clean[13];   /* 去掉分隔符后的纯 hex 串 */
    int   n;           /* 已收集 hex 字符数        */
    int   i;           /* 循环索引                */
} sv_bt_mac_parse_t;

static int hex_val(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static sv_bool_t sv_bt_parse_mac(const char *str, sv_uint8_t mac[6])
{
    if (str == NULL)
    {
        return SV_FALSE;
    }

    sv_bt_mac_parse_t ctx = { 0 };

    while (*str != '\0' && ctx.n < 12)
    {
        char c = *str++;
        if (c == ':' || c == '-' || c == ' ')
        {
            continue;
        }
        if (hex_val(c) < 0)
        {
            return SV_FALSE;
        }
        ctx.clean[ctx.n++] = c;
    }
    ctx.clean[ctx.n] = '\0';

    if (ctx.n != 12)
    {
        return SV_FALSE;
    }

    for (ctx.i = 0; ctx.i < 6; ctx.i++)
    {
        int hi = hex_val(ctx.clean[ctx.i * 2]);
        int lo = hex_val(ctx.clean[ctx.i * 2 + 1]);
        if (hi < 0 || lo < 0)
        {
            return SV_FALSE;
        }
        mac[ctx.i] = (sv_uint8_t)((hi << 4) | lo);
    }
    return SV_TRUE;
}

/* 简单的十进制字符串转整数(非负), 避免引入 stdlib 的 atoi 依赖 */
static sv_int32_t sv_bt_atoi_decimal(const char *str)
{
    if (str == NULL)
    {
        return -1;
    }

    sv_int32_t val = 0;
    sv_bool_t  valid = SV_FALSE;
    while (*str >= '0' && *str <= '9')
    {
        val = val * 10 + (*str - '0');
        valid = SV_TRUE;
        str++;
    }
    return valid ? val : -1;
}

/* 用当前已连接的经典设备 MAC 填充 bt_notify_device_mac_t,
 * 供 AVRCP ext 接口(bt_interface_avrcp_*_ext)使用。
 * 返回 SV_TRUE 表示已成功填充, SV_FALSE 表示无经典连接。 */
static sv_bool_t sv_bt_fill_conn_mac(bt_notify_device_mac_t *mac)
{
    if (mac == NULL)
    {
        return SV_FALSE;
    }
    /* 媒体控制(AVRCP)应作用于手机: 优先用手机角色槽(手机连接时已写入 s_bt_role_dev) */
    sv_uint8_t phone_mac[6];
    if (sv_bt_get_role_mac(SV_BT_ROLE_PHONE, phone_mac))
    {
        memcpy(mac->addr, phone_mac, 6);
        SV_LOG_INFO("MEDIA target=PHONE %02X:%02X:%02X:%02X:%02X:%02X",
                    phone_mac[0], phone_mac[1], phone_mac[2],
                    phone_mac[3], phone_mac[4], phone_mac[5]);
        return SV_TRUE;
    }
    if (s_bt_status.link_type != SV_BT_LINK_CLASSIC || !s_bt_status.connected)
    {
        SV_LOG_INFO("BT MEDIA ignored: no classic connection");
        return SV_FALSE;
    }
    memcpy(mac->addr, s_bt_status.addr, 6);
    SV_LOG_INFO("MEDIA target=fallback(last) %02X:%02X:%02X:%02X:%02X:%02X",
                s_bt_status.addr[0], s_bt_status.addr[1], s_bt_status.addr[2],
                s_bt_status.addr[3], s_bt_status.addr[4], s_bt_status.addr[5]);
    return SV_TRUE;
}

/* 连接/断开目标设备时需要启用(或关闭)的 BT profile 全集
 * - BT_PROFILE_HFP  : 蓝牙通话 (Hands-Free Profile)
 * - BT_PROFILE_A2DP : 蓝牙音乐 (Advanced Audio Distribution)
 * - BT_PROFILE_AVRCP: 媒体控制 (Audio/Video Remote Control)
 * 用途: 作为"连接哪些 profile"的唯一数据源。sv_bt_connect_target() 及各断开
 *       函数通过 SV_BT_CONN_PROFILE_NUM 遍历本数组, 依次对每个 profile 调用
 *       连接/断开接口。因此在此增删 profile 会自动同步到"连接"与"断开"两套流程,
 *       无需分别修改两处。
 * 注: 数组为 static const, 编译后存于 .rodata(只读 flash), 运行时不占 RAM。 */
static const bt_profile_t s_bt_conn_profiles[] =
{
    BT_PROFILE_HFP,
    BT_PROFILE_A2DP,
    BT_PROFILE_AVRCP,
};
#define SV_BT_CONN_PROFILE_NUM  (sizeof(s_bt_conn_profiles) / sizeof(s_bt_conn_profiles[0]))

typedef bt_err_t (*sv_bt_conn_func_t)(unsigned char *, bt_profile_t);

static void sv_bt_connect_target(const sv_uint8_t mac[6],
                                 const char *target_name,
                                 sv_bt_conn_func_t conn_func)
{
    if (!s_bt_stack_ready)
    {
        SV_LOG_INFO("BT CONN(%s) ignored: stack not ready", target_name);
        return;
    }

    SV_LOG_INFO("BT CONN(%s): %02X:%02X:%02X:%02X:%02X:%02X",
                target_name,
                mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

    sv_uint32_t i;
    for (i = 0; i < SV_BT_CONN_PROFILE_NUM; i++)
    {
        bt_err_t ret = conn_func((unsigned char *)mac, s_bt_conn_profiles[i]);
        SV_LOG_INFO("BT CONN(%s): profile[%u] ret=%d",
                    target_name, (unsigned int)i, (int)ret);
    }
}

static int cmd_bt_conn_phone(int argc, char **argv)
{
    sv_uint8_t mac[6];
    if (argc < 2 || !sv_bt_parse_mac(argv[1], mac))
    {
        SV_LOG_INFO("BT CONN_PHONE: usage: bt_conn_phone <mac12> (e.g. 112233445566)");
        return -1;
    }
    sv_bt_set_role_mac(SV_BT_ROLE_PHONE, mac);
    sv_bt_connect_target(mac, "PHONE", bt_interface_conn_ext);
    return 0;
}

static int cmd_bt_conn_ear1(int argc, char **argv)
{
    sv_uint8_t mac[6];
    if (argc < 2 || !sv_bt_parse_mac(argv[1], mac))
    {
        SV_LOG_INFO("BT CONN_EAR1: usage: bt_conn_ear1 <mac12>");
        return -1;
    }
    sv_bt_set_role_mac(SV_BT_ROLE_EAR1, mac);
    sv_bt_connect_target(mac, "EAR1", bt_interface_conn_to_source_ext);
    return 0;
}

static int cmd_bt_conn_ear2(int argc, char **argv)
{
    sv_uint8_t mac[6];
    if (argc < 2 || !sv_bt_parse_mac(argv[1], mac))
    {
        SV_LOG_INFO("BT CONN_EAR2: usage: bt_conn_ear2 <mac12>");
        return -1;
    }
    sv_bt_set_role_mac(SV_BT_ROLE_EAR2, mac);
    sv_bt_connect_target(mac, "EAR2", bt_interface_conn_to_source_ext);
    return 0;
}

/* 断开时按连接时的 profile 全集逐个断开, 与 sv_bt_connect_target 对称 */
static void sv_bt_disconnect_target(const sv_uint8_t mac[6],
                                    const char *target_name)
{
    if (!s_bt_stack_ready)
    {
        SV_LOG_INFO("BT DISC(%s) ignored: stack not ready", target_name);
        return;
    }

    SV_LOG_INFO("BT DISC(%s): %02X:%02X:%02X:%02X:%02X:%02X",
                target_name,
                mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

    sv_uint32_t i;
    for (i = 0; i < SV_BT_CONN_PROFILE_NUM; i++)
    {
        bt_err_t ret = bt_interface_disc_ext((unsigned char *)mac, s_bt_conn_profiles[i]);
        SV_LOG_INFO("BT DISC(%s): profile[%u] ret=%d",
                    target_name, (unsigned int)i, (int)ret);
    }
}

static int cmd_bt_disconn(int argc, char **argv)
{
    sv_uint8_t mac[6];
    if (argc < 2 || !sv_bt_parse_mac(argv[1], mac))
    {
        SV_LOG_INFO("BT DISC: usage: bt_disconn <mac12> (e.g. 112233445566)");
        return -1;
    }
    sv_bt_disconnect_target(mac, "SPEC");
    return 0;
}

static int cmd_bt_disconn_phone(int argc, char **argv)
{
    sv_uint8_t mac[6];
    if (argc < 2 || !sv_bt_parse_mac(argv[1], mac))
    {
        SV_LOG_INFO("BT DISC_PHONE: usage: bt_disconn_phone <mac12> (e.g. 112233445566)");
        return -1;
    }
    sv_bt_disconnect_target(mac, "PHONE");
    return 0;
}

static int cmd_bt_disconn_ear1(int argc, char **argv)
{
    sv_uint8_t mac[6];
    if (argc < 2 || !sv_bt_parse_mac(argv[1], mac))
    {
        SV_LOG_INFO("BT DISC_EAR1: usage: bt_disconn_ear1 <mac12>");
        return -1;
    }
    sv_bt_disconnect_target(mac, "EAR1");
    return 0;
}

static int cmd_bt_disconn_ear2(int argc, char **argv)
{
    sv_uint8_t mac[6];
    if (argc < 2 || !sv_bt_parse_mac(argv[1], mac))
    {
        SV_LOG_INFO("BT DISC_EAR2: usage: bt_disconn_ear2 <mac12>");
        return -1;
    }
    sv_bt_disconnect_target(mac, "EAR2");
    return 0;
}

static int cmd_bt_disconn_cur(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    if (!s_bt_status.connected)
    {
        SV_LOG_INFO("BT DISC_CUR: no device connected");
        return -1;
    }
    sv_bt_disconnect_target(s_bt_status.addr, "CUR");
    return 0;
}

/* 断开所有已连接设备 — 遍历连接列表, 复用与 bt_disconn_phone/ear1/ear2
 * 相同的底层接口 sv_bt_disconnect_target, 仅日志标签用 ALL */
static int cmd_bt_disconn_all(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    sv_uint32_t i;
    sv_uint32_t cnt = 0;
    for (i = 0; i < SV_BT_CONN_LIST_MAX; i++)
    {
        if (!s_bt_conn_list[i].in_use)
        {
            continue;
        }
        sv_bt_disconnect_target(s_bt_conn_list[i].addr, "ALL");
        cnt++;
    }

    if (cnt == 0)
    {
        SV_LOG_INFO("BT DISC_ALL: no device connected");
    }
    else
    {
        SV_LOG_INFO("BT DISC_ALL: requested disconnect for %u device(s)",
                    (unsigned int)cnt);
    }
    return 0;
}

/* ======================================================================
 * AVRCP 媒体控制 Shell 命令 (仅测试用)
 *   需先与手机建立经典蓝牙 + AVRCP 连接(见 bt_conn_phone 等)。
 *     bt_play       -> 播放
 *     bt_pause      -> 暂停
 *     bt_stop       -> 停止
 *     bt_prev       -> 上一曲
 *     bt_next       -> 下一曲
 *     bt_set_vol 80 -> 设置绝对音量(0~127)
 *     bt_media      -> 查询当前媒体状态
 * ====================================================================== */
static int cmd_bt_play(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    if (!s_bt_stack_ready) { SV_LOG_INFO("BT PLAY ignored: stack not ready"); return 0; }
    bt_notify_device_mac_t mac;
    if (!sv_bt_fill_conn_mac(&mac)) { return -1; }
    SV_LOG_INFO("SHELL: bt_play invoked");
    bt_interface_avrcp_play_ext(&mac);
    return 0;
}

static int cmd_bt_pause(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    if (!s_bt_stack_ready) { SV_LOG_INFO("BT PAUSE ignored: stack not ready"); return 0; }
    bt_notify_device_mac_t mac;
    if (!sv_bt_fill_conn_mac(&mac)) { return -1; }
    SV_LOG_INFO("SHELL: bt_pause invoked");
    bt_interface_avrcp_pause_ext(&mac);
    return 0;
}

static int cmd_bt_stop(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    if (!s_bt_stack_ready) { SV_LOG_INFO("BT STOP ignored: stack not ready"); return 0; }
    bt_notify_device_mac_t mac;
    if (!sv_bt_fill_conn_mac(&mac)) { return -1; }
    SV_LOG_INFO("SHELL: bt_stop invoked");
    bt_interface_avrcp_stop_ext(&mac);
    return 0;
}

static int cmd_bt_prev(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    if (!s_bt_stack_ready) { SV_LOG_INFO("BT PREV ignored: stack not ready"); return 0; }
    bt_notify_device_mac_t mac;
    if (!sv_bt_fill_conn_mac(&mac)) { return -1; }
    SV_LOG_INFO("SHELL: bt_prev invoked");
    bt_interface_avrcp_previous_ext(&mac);
    return 0;
}

static int cmd_bt_next(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    if (!s_bt_stack_ready) { SV_LOG_INFO("BT NEXT ignored: stack not ready"); return 0; }
    bt_notify_device_mac_t mac;
    if (!sv_bt_fill_conn_mac(&mac)) { return -1; }
    SV_LOG_INFO("SHELL: bt_next invoked");
    bt_interface_avrcp_next_ext(&mac);
    return 0;
}

static int cmd_bt_set_vol(int argc, char **argv)
{
    if (argc < 2) { SV_LOG_INFO("BT SET_VOL: usage: bt_set_vol <0~127>"); return -1; }
    if (!s_bt_stack_ready) { SV_LOG_INFO("BT SET_VOL ignored: stack not ready"); return 0; }
    sv_int32_t vol = sv_bt_atoi_decimal(argv[1]);
    if (vol < 0 || vol > 127)
    {
        SV_LOG_INFO("BT SET_VOL: volume %d out of range (0~127)", (int)vol);
        return -1;
    }
    bt_notify_device_mac_t mac;
    if (!sv_bt_fill_conn_mac(&mac)) { return -1; }
    SV_LOG_INFO("SHELL: bt_set_vol invoked, vol=%d", (int)vol);
    bt_interface_avrcp_set_absolute_volume_as_ct_role_ext(&mac, (sv_uint8_t)vol);
    return 0;
}

static int cmd_bt_media(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    const char *desc = (s_bt_media.play_status == SV_BT_MEDIA_PLAYING) ? "PLAYING"
                     : (s_bt_media.play_status == SV_BT_MEDIA_PAUSED)  ? "PAUSED"
                     : "STOPPED";
    SV_LOG_INFO("BT MEDIA: status=%s abs_vol=%u local_vol=%u track_changed=%u progress=%u ms",
                desc,
                (unsigned int)s_bt_media.abs_volume,
                (unsigned int)s_bt_media.local_volume,
                (unsigned int)s_bt_media.track_changed,
                (unsigned int)s_bt_media.progress_ms);
    return 0;
}

#ifdef CFG_AV_SHARING
/* ======================================================================
 * A2DP 音乐转发 Shell 命令 (仅测试用)
 *   前提: 先用 bt_conn_phone 连手机(音源/SRC), bt_conn_ear1 连耳机(SNK)
 *     bt_music_relay start   -> 开启转发: 手机音乐经板子中继到耳机
 *     bt_music_relay stop    -> 停止转发
 *     bt_music_relay status  -> 查看使能/源流状态
 * ====================================================================== */
static int cmd_bt_music_relay(int argc, char **argv)
{
    if (argc < 2)
    {
        SV_LOG_INFO("BT MUSIC_RELAY: usage: bt_music_relay <start|stop|status>");
        return -1;
    }

    if (strcmp(argv[1], "start") == 0)
    {
        if (!s_bt_stack_ready)
        {
            SV_LOG_INFO("BT MUSIC_RELAY ignored: stack not ready");
            return 0;
        }
        s_a2dp_relay.enabled = 1;
        rt_ringbuffer32_reset(&s_a2dp_relay.rb);
        SV_LOG_INFO("BT MUSIC_RELAY: enabled, triggering source stream if ear is playing");
        bts2s_av_inst_data *inst = bt_av_get_inst_data();
        uint8_t c, s;
        for (c = 0; c < MAX_CONNS; c++)
        {
            if (inst->con[c].st == avconned_streaming && inst->con[c].cfg == AV_AUDIO_SNK)
            {
                for (s = 0; s < MAX_CONNS; s++)
                {
                    if (inst->con[s].st == avconned_open && inst->con[s].cfg == AV_AUDIO_SRC)
                    {
                        if (bt_av_get_src_streaming_number() == 0)
                            s_a2dp_relay.need_trigger = 1;
                        bt_av_start_stream(s);
                    }
                }
                break;
            }
        }
    }
    else if (strcmp(argv[1], "stop") == 0)
    {
        s_a2dp_relay.enabled = 0;
        bts2s_av_inst_data *inst = bt_av_get_inst_data();
        uint8_t c;
        for (c = 0; c < MAX_CONNS; c++)
        {
            if (inst->con[c].st == avconned_streaming && inst->con[c].cfg == AV_AUDIO_SRC)
            {
                bt_av_suspend_stream(c);
            }
        }
        SV_LOG_INFO("BT MUSIC_RELAY: disabled");
    }
    else if (strcmp(argv[1], "status") == 0)
    {
        SV_LOG_INFO("BT MUSIC_RELAY: enabled=%u src_streaming=%u",
                    (unsigned int)s_a2dp_relay.enabled,
                    (unsigned int)bt_av_get_src_streaming_number());
    }
    else
    {
        SV_LOG_INFO("BT MUSIC_RELAY: unknown subcmd '%s'", argv[1]);
        return -1;
    }
    return 0;
}
#endif /* CFG_AV_SHARING */

#ifdef CFG_PBAP_CLT
/* ======================================================================
 * PBAP 电话本/通话记录 Shell 命令 (仅测试用, 分步执行)
 *   流程: ①连接 -> ②选本 -> ③拉取(完成后一次性打印全部)
 *     bt_pbap_connect [mac12]        -> 步骤1: 建立 PBAP 连接(默认连角色手机)
 *     bt_pbap_set <pb|ich|och|mch|cch> -> 步骤2: 选定电话本/通话记录
 *     bt_pbap_pull                   -> 步骤3: 拉取, 完成后一次性打印全部条目
 *     bt_pbap_disconn                -> 断开 PBAP
 *     bt_pbap_status                 -> 打印连接状态 + 已缓存 vcard 列表
 *   book 取值(对应手机对外暴露的存储位置):
 *     pb  - 电话本/通讯录            (PBAP_PB,  Phone Book)
 *     ich - 已接来电记录            (PBAP_ICH, Incoming Call History)
 *     och - 已拨电话记录            (PBAP_OCH, Outgoing Call History)
 *     mch - 未接来电记录            (PBAP_MCH, Missed Call History)
 *     cch - 全部通话记录(合并视图)  (PBAP_CCH, Combined Call History = ich+och+mch)
 * ====================================================================== */

/* 解析命令行的 book 参数到 PBAP 电话本枚举, 返回 0 成功 / -1 未知 book */
static sv_int8_t sv_bt_pbap_parse_book(const char *arg, U8 *book)
{
    if      (strcmp(arg, "pb")  == 0) *book = PBAP_PB;
    else if (strcmp(arg, "ich") == 0) *book = PBAP_ICH;
    else if (strcmp(arg, "och") == 0) *book = PBAP_OCH;
    else if (strcmp(arg, "mch") == 0) *book = PBAP_MCH;
    else if (strcmp(arg, "cch") == 0) *book = PBAP_CCH;
    else return -1;   /* 未知 book, 调用方负责提示用法 */
    return 0;
}

/* 步骤1: 建立 PBAP 连接(默认连角色手机, 传 mac12 则覆盖) */
static int cmd_bt_pbap_connect(int argc, char **argv)
{
    sv_uint8_t mac[6];
    if (argc >= 2)
    {
        if (!sv_bt_parse_mac(argv[1], mac))
        {
            SV_LOG_INFO("PBAP connect: invalid mac '%s' (e.g. 112233445566)", argv[1]);
            return -1;
        }
    }
    else
    {
        /* 未指定 MAC: 优先取角色槽里的手机 MAC; 无则回退到当前经典连接 */
        if (sv_bt_get_role_mac(SV_BT_ROLE_PHONE, mac))
        {
            SV_LOG_INFO("PBAP connect: use role phone mac");
        }
        else if (s_bt_status.link_type == SV_BT_LINK_CLASSIC && s_bt_status.connected)
        {
            memcpy(mac, s_bt_status.addr, 6);
            SV_LOG_INFO("PBAP connect: use classic linked mac");
        }
        else
        {
            SV_LOG_INFO("PBAP connect: no phone connected, please provide mac12");
            return -1;
        }
    }
    sv_bt_pbap_connect(mac);
    return 0;
}

/* 步骤2: 选定电话本/通话记录(发 set_pb, 等 SET_PATH_CFM 置 READY) */
static int cmd_bt_pbap_set(int argc, char **argv)
{
    if (argc < 2)
    {
        SV_LOG_INFO("PBAP usage: bt_pbap_set <pb|ich|och|mch|cch>");
        return -1;
    }
    U8 book;
    if (sv_bt_pbap_parse_book(argv[1], &book) != 0)
    {
        SV_LOG_INFO("PBAP unknown book '%s', usage: bt_pbap_set <pb|ich|och|mch|cch>",
                    argv[1]);
        return -1;
    }
    sv_bt_pbap_request_book(PBAP_LOCAL, book);
    return 0;
}

/* 步骤3: 拉取当前选定电话本(须先 bt_pbap_set), 完成后一次性打印全部 */
static int cmd_bt_pbap_pull(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    sv_bt_pbap_pull();
    return 0;
}

static int cmd_bt_pbap_disconn(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    sv_bt_pbap_disconnect();
    return 0;
}

static int cmd_bt_pbap_status(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    SV_LOG_INFO("PBAP STATUS: state=%u connected=%u cnt=%u addr=%02X:%02X:%02X:%02X:%02X:%02X",
                (unsigned int)s_bt_pbap.state, (unsigned int)s_bt_pbap.connected,
                (unsigned int)s_bt_pbap.entry_cnt,
                s_bt_pbap.addr[0], s_bt_pbap.addr[1], s_bt_pbap.addr[2],
                s_bt_pbap.addr[3], s_bt_pbap.addr[4], s_bt_pbap.addr[5]);

    sv_uint32_t i;
    for (i = 0; i < SV_BT_PBAP_ENTRY_MAX; i++)
    {
        sv_bt_pbap_entry_t *e = &s_bt_pbap.entries[i];
        if (e->number[0] == '\0')
        {
            continue;
        }
        SV_LOG_INFO("  [%u] %s book=%u type=%u name=%s num=%s time=%s",
                    (unsigned int)i,
                    (e->is_contact ? "contact" : "calllog"),
                    (unsigned int)e->phone_book, (unsigned int)e->call_type,
                    e->name, e->number, e->time);
    }
    return 0;
}

#endif /* CFG_PBAP_CLT */

/* ======================================================================
 * 配对信息管理: 查询/删除指定/清除全部
 *   底层走 bt_connection_manager(BT_CM) 的同步 API:
 *     - 查询:  bt_cm_get_bonded_dev()  -> bt_cm_bonded_dev_t.info[BT_CM_MAX_BOND]
 *     - 删指定: bt_cm_delete_bonded_devs_and_linkkey(addr)
 *     - 清所有: bt_cm_delete_bonded_devs()
 *   注意: 协议栈删除配对后不会向应用层回调, 因此本地状态(角色槽 /
 *   连接表)的同步清理放在命令内同步完成, 与 ACL_DISCONNECTED 里一致。
 * ====================================================================== */

/* 删除某一配对后, 同步清理本地状态(角色槽 + 连接表 + 断连),
 * 避免"配对被删但连接/角色槽残留" */
static void sv_bt_on_pair_removed(const sv_uint8_t mac[6])
{
    if (mac == NULL)
    {
        return;
    }
    sv_bt_clear_role_mac_by_addr(mac);
    sv_bt_conn_list_remove_by_addr(mac);
    sv_bt_disconnect_target(mac, "PAIR_DEL");
    SV_LOG_INFO("BT PAIR removed, local state cleared");
}

/* 清除所有配对后, 同步清理本地全部状态 */
static void sv_bt_on_all_pair_cleared(void)
{
    sv_uint32_t i;

    for (i = 0; i < SV_BT_ROLE_NUM; i++)
    {
        s_bt_role_dev[i].in_use = 0;
        memset(s_bt_role_dev[i].addr, 0, 6);
    }

    for (i = 0; i < SV_BT_CONN_LIST_MAX; i++)
    {
        if (s_bt_conn_list[i].in_use)
        {
            sv_bt_disconnect_target(s_bt_conn_list[i].addr, "PAIR_CLR");
            s_bt_conn_list[i].in_use = 0;
        }
    }
    SV_LOG_INFO("BT PAIR all cleared, local state reset");
}

/* 查询并打印所有已配对设备(索引 + 类型 + MAC) */
static int cmd_bt_pair_list(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    bt_cm_bonded_dev_t *bonded = bt_cm_get_bonded_dev();
    if (bonded == NULL)
    {
        SV_LOG_INFO("BT PAIR_LIST: no bonded table");
        return -1;
    }

    sv_uint32_t i;
    sv_uint32_t cnt = 0;
    for (i = 0; i < BT_CM_MAX_BOND; i++)
    {
        if (bonded->info[i].is_use == 0)
        {
            continue;
        }
        sv_uint8_t mac[6];
        bt_addr_convert(&bonded->info[i].bd_addr, (uint8_t *)mac);
        const char *type = (bonded->info[i].link_type == BT_LINK_PHONE) ? "PHONE" : "EARPHONE";
        SV_LOG_INFO("[%u] %s %02X:%02X:%02X:%02X:%02X:%02X",
                    (unsigned int)i, type,
                    mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
        cnt++;
    }
    SV_LOG_INFO("BT PAIR_LIST: total %u bonded", (unsigned int)cnt);
    return 0;
}

/* 删除指定 MAC 配对, 并同步清理本地状态 */
static int cmd_bt_pair_del(int argc, char **argv)
{
    sv_uint8_t mac[6];
    if (argc < 2 || !sv_bt_parse_mac(argv[1], mac))
    {
        SV_LOG_INFO("BT PAIR_DEL: usage: bt_pair_del <mac12> (e.g. 112233445566)");
        return -1;
    }
    bt_cm_delete_bonded_devs_and_linkkey((uint8_t *)mac);
    sv_bt_on_pair_removed(mac);
    SV_LOG_INFO("BT PAIR_DEL: removed %02X:%02X:%02X:%02X:%02X:%02X",
                mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    return 0;
}

/* 清除所有配对, 并同步清理本地全部状态 */
static int cmd_bt_pair_clear(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    bt_cm_delete_bonded_devs();
    sv_bt_on_all_pair_cleared();
    return 0;
}

#ifdef CFG_BT_VOICE_RELAY
/* ======================================================================
 * HFP 通话控制 Shell 命令 (仅测试/调试用)
 *   前提: 已用 bt_conn_phone 连手机(板子=HF), bt_conn_ear1 连耳机(板子=AG)
 *   通话语音由 bt_hfp_relay_mgr 在 SCO 建立时自动转发给耳机, 无需手动转发。
 *     bt_hfp_dial <number>   -> 拨号(给手机发起去电)
 *     bt_hfp_redial          -> 重拨最后一个号码
 *     bt_hfp_answer          -> 接听来电
 *     bt_hfp_hangup          -> 挂断当前通话
 *     bt_hfp_dtmf <0-9*#>    -> 发送 DTMF 按键音
 *     bt_hfp_speakvol <0~15> -> 设置扬声器(耳机)音量并同步私有音量
 *     bt_hfp_vr <0|1>        -> 语音识别开关
 *     bt_hfp_batt <0~100>    -> 上报电池电量给手机
 *     bt_hfp_localnum        -> 查询本机号码
 *     bt_hfp_remotenum       -> 查询对端号码
 *     bt_hfp_callstatus      -> 查询远端通话状态
 *     bt_hfp_status          -> 打印中继上下文(HF/AG 通道 + SCO 状态)
 *     bt_hfp_audio_con       -> 手动建立耳机侧 SCO 语音链路(调试)
 *     bt_hfp_audio_disc      -> 手动断开耳机侧 SCO 语音链路(调试)
 * ====================================================================== */

/* 取当前中继上下文(含 HF/AG 通道地址与 SCO 状态) */
static sv_bt_hfp_relay_context_t *sv_bt_hfp_relay_ctx(void)
{
    return sv_bt_hfp_relay_get_context();
}

static int cmd_bt_hfp_dial(int argc, char **argv)
{
    if (argc < 2)
    {
        SV_LOG_INFO("BT HFP DIAL: usage: bt_hfp_dial <number>");
        return -1;
    }
    if (!s_bt_stack_ready) { SV_LOG_INFO("BT HFP DIAL ignored: stack not ready"); return 0; }
    SV_LOG_INFO("SHELL: bt_hfp_dial '%s'", argv[1]);
    bt_interface_hf_out_going_call((sv_uint16_t)strlen(argv[1]), argv[1]);
    return 0;
}

static int cmd_bt_hfp_redial(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    if (!s_bt_stack_ready) { SV_LOG_INFO("BT HFP REDIAL ignored: stack not ready"); return 0; }
    SV_LOG_INFO("SHELL: bt_hfp_redial");
    bt_interface_start_last_num_dial_req_send();
    return 0;
}

static int cmd_bt_hfp_answer(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    if (!s_bt_stack_ready) { SV_LOG_INFO("BT HFP ANSWER ignored: stack not ready"); return 0; }
    SV_LOG_INFO("SHELL: bt_hfp_answer");
    bt_interface_start_hf_answer_req_send();
    return 0;
}

static int cmd_bt_hfp_hangup(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    if (!s_bt_stack_ready) { SV_LOG_INFO("BT HFP HANGUP ignored: stack not ready"); return 0; }
    SV_LOG_INFO("SHELL: bt_hfp_hangup");
    bt_interface_handup_call();
    return 0;
}

static int cmd_bt_hfp_dtmf(int argc, char **argv)
{
    if (argc < 2 || argv[1][0] == '\0')
    {
        SV_LOG_INFO("BT HFP DTMF: usage: bt_hfp_dtmf <0-9*#>");
        return -1;
    }
    if (!s_bt_stack_ready) { SV_LOG_INFO("BT HFP DTMF ignored: stack not ready"); return 0; }
    SV_LOG_INFO("SHELL: bt_hfp_dtmf '%c'", argv[1][0]);
    bt_interface_start_dtmf_req_send(argv[1][0]);
    return 0;
}

static int cmd_bt_hfp_speakvol(int argc, char **argv)
{
    if (argc < 2) { SV_LOG_INFO("BT HFP SPEAKVOL: usage: bt_hfp_speakvol <0~15>"); return -1; }
    if (!s_bt_stack_ready) { SV_LOG_INFO("BT HFP SPEAKVOL ignored: stack not ready"); return 0; }
    sv_int32_t vol = sv_bt_atoi_decimal(argv[1]);
    if (vol < 0 || vol > 15)
    {
        SV_LOG_INFO("BT HFP SPEAKVOL: volume %d out of range (0~15)", (int)vol);
        return -1;
    }
    SV_LOG_INFO("SHELL: bt_hfp_speakvol %d", (int)vol);
    bt_interface_set_speaker_volume((sv_uint8_t)vol);
#if defined(AUDIO_USING_MANAGER)
    audio_server_set_private_volume(AUDIO_TYPE_BT_VOICE, (sv_uint8_t)vol);
#endif
    return 0;
}

static int cmd_bt_hfp_vr(int argc, char **argv)
{
    if (argc < 2) { SV_LOG_INFO("BT HFP VR: usage: bt_hfp_vr <0|1>"); return -1; }
    if (!s_bt_stack_ready) { SV_LOG_INFO("BT HFP VR ignored: stack not ready"); return 0; }
    sv_int32_t on = sv_bt_atoi_decimal(argv[1]);
    SV_LOG_INFO("SHELL: bt_hfp_vr %d", (int)on);
    bt_interface_voice_recog((sv_uint8_t)on);
    return 0;
}

static int cmd_bt_hfp_batt(int argc, char **argv)
{
    if (argc < 2) { SV_LOG_INFO("BT HFP BATT: usage: bt_hfp_batt <0~100>"); return -1; }
    if (!s_bt_stack_ready) { SV_LOG_INFO("BT HFP BATT ignored: stack not ready"); return 0; }
    sv_int32_t lvl = sv_bt_atoi_decimal(argv[1]);
    if (lvl < 0 || lvl > 100)
    {
        SV_LOG_INFO("BT HFP BATT: level %d out of range (0~100)", (int)lvl);
        return -1;
    }
    SV_LOG_INFO("SHELL: bt_hfp_batt %d", (int)lvl);
    bt_interface_hf_update_battery((sv_uint8_t)lvl);
    return 0;
}

static int cmd_bt_hfp_localnum(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    bt_interface_get_ph_num();
    return 0;
}

static int cmd_bt_hfp_remotenum(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    bt_interface_get_remote_ph_num();
    return 0;
}

static int cmd_bt_hfp_callstatus(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    bt_interface_get_remote_call_status();
    return 0;
}

static int cmd_bt_hfp_status(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    sv_bt_hfp_relay_context_t *ctx = sv_bt_hfp_relay_ctx();
    if (ctx == NULL)
    {
        SV_LOG_INFO("BT HFP STATUS: no context");
        return -1;
    }
    SV_LOG_INFO("BT HFP STATUS: hf_ch=%u ag_ch=%u ag_sco=%u",
                (unsigned int)ctx->hf_channel,
                (unsigned int)ctx->ag_channel,
                (unsigned int)ctx->hfp_ag_sco_state);
    SV_LOG_INFO("  HF MAC %02X:%02X:%02X:%02X:%02X:%02X",
                ctx->hf_mac.addr[0], ctx->hf_mac.addr[1], ctx->hf_mac.addr[2],
                ctx->hf_mac.addr[3], ctx->hf_mac.addr[4], ctx->hf_mac.addr[5]);
    SV_LOG_INFO("  AG MAC %02X:%02X:%02X:%02X:%02X:%02X",
                ctx->ag_mac.addr[0], ctx->ag_mac.addr[1], ctx->ag_mac.addr[2],
                ctx->ag_mac.addr[3], ctx->ag_mac.addr[4], ctx->ag_mac.addr[5]);
    return 0;
}

/* 手动建立/断开耳机侧 SCO 语音链路(调试用) */
static int cmd_bt_hfp_audio_con(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    sv_bt_hfp_relay_context_t *ctx = sv_bt_hfp_relay_ctx();
    if (ctx == NULL || ctx->ag_channel == SV_BT_HFP_RELAY_INVALID_CHANNEL)
    {
        SV_LOG_INFO("BT HFP AUDIO_CON: no earphone(AG) connected");
        return -1;
    }
    BTS2S_BD_ADDR dest_addr;
    bt_addr_convert_to_bts((bd_addr_t *)&ctx->ag_mac, &dest_addr);
    SV_LOG_INFO("SHELL: bt_hfp_audio_con -> earphone");
    bt_hfp_connect_audio(&dest_addr);
    return 0;
}

static int cmd_bt_hfp_audio_disc(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    sv_bt_hfp_relay_context_t *ctx = sv_bt_hfp_relay_ctx();
    if (ctx == NULL || ctx->ag_channel == SV_BT_HFP_RELAY_INVALID_CHANNEL)
    {
        SV_LOG_INFO("BT HFP AUDIO_DISC: no earphone(AG) connected");
        return -1;
    }
    BTS2S_BD_ADDR dest_addr;
    bt_addr_convert_to_bts((bd_addr_t *)&ctx->ag_mac, &dest_addr);
    SV_LOG_INFO("SHELL: bt_hfp_audio_disc -> earphone");
    bt_hfp_disconnect_audio(&dest_addr);
    return 0;
}

/* ===================== 双耳机对讲实现 ===================== */
/* 判断 SCO 归属并启用对应耳机的语音转发; 两路都 up 后由 SDK 把两路 AG SCO 互桥 */
static void sv_bt_intercom_handle_sco_event(uint16_t event_id,
                                            bt_notify_device_sco_info_t *sco_info)
{
    if ((sco_info == NULL) || (sco_info->sco_type != BT_NOTIFY_HFP_AG))
    {
        /* 对讲只关心板子作为 AG 与两路耳机建立的语音链路 */
        return;
    }

    /* 说明: bt_notify_device_sco_info_t.para 真实类型为 bt_device_sco_conn_para_t,
     * 其 MAC 字段名并非 .addr(已编译确认); 且对讲激活时进入本函数的 AG SCO 只可能
     * 是 ear1/ear2 两条(手机 HF SCO 已在事件分发处被拦截/过滤), 故无需从 para 取 MAC
     * 区分设备, 直接对该 SCO 开/关语音桥接即可。SDK 的 hfp_audio_relay_option 会把
     * 当前 SCO 与另一条已存在的 SCO 互桥, 两条都开桥即实现双耳机互讲。 */
    if (event_id == BT_NOTIFY_COMMON_SCO_CONNECTED)
    {
        hfp_audio_relay_option(&sco_info->para, 1);
        s_intercom.sco_up_count++;
        SV_LOG_INFO("INTERCOM: ear SCO up (count=%u)",
                    (unsigned int)s_intercom.sco_up_count);
    }
    else if (event_id == BT_NOTIFY_COMMON_SCO_DISCONNECTED)
    {
        hfp_audio_relay_option(&sco_info->para, 0);
        if (s_intercom.sco_up_count > 0)
        {
            s_intercom.sco_up_count--;
        }
        SV_LOG_INFO("INTERCOM: ear SCO down (count=%u)",
                    (unsigned int)s_intercom.sco_up_count);
    }
}

static int cmd_intercom(int argc, char **argv)
{
    if (argc < 2)
    {
        SV_LOG_INFO("INTERCOM: usage: intercom <start|stop|status>");
        return -1;
    }

    if (strcmp(argv[1], "start") == 0)
    {
        if (!sv_bt_get_role_mac(SV_BT_ROLE_EAR1, s_intercom.ear1_mac) ||
            !sv_bt_get_role_mac(SV_BT_ROLE_EAR2, s_intercom.ear2_mac))
        {
            SV_LOG_INFO("INTERCOM: need both ear1 & ear2 connected first");
            return -1;
        }
        s_intercom.state = SV_BT_INTERCOM_ACTIVE;

        BTS2S_BD_ADDR a1, a2;
        bt_addr_convert_to_bts((bd_addr_t *)s_intercom.ear1_mac, &a1);
        bt_addr_convert_to_bts((bd_addr_t *)s_intercom.ear2_mac, &a2);
        bt_hfp_connect_audio(&a1);
        bt_hfp_connect_audio(&a2);
        SV_LOG_INFO("INTERCOM: started (connect audio to ear1 & ear2)");
    }
    else if (strcmp(argv[1], "stop") == 0)
    {
        BTS2S_BD_ADDR a1, a2;
        bt_addr_convert_to_bts((bd_addr_t *)s_intercom.ear1_mac, &a1);
        bt_addr_convert_to_bts((bd_addr_t *)s_intercom.ear2_mac, &a2);
        bt_hfp_disconnect_audio(&a1);
        bt_hfp_disconnect_audio(&a2);
        s_intercom.state        = SV_BT_INTERCOM_IDLE;
        s_intercom.sco_up_count = 0;
        SV_LOG_INFO("INTERCOM: stopped");
    }
    else if (strcmp(argv[1], "status") == 0)
    {
        SV_LOG_INFO("INTERCOM: state=%u sco_up_count=%u",
                    (unsigned int)s_intercom.state,
                    (unsigned int)s_intercom.sco_up_count);
    }
    else
    {
        SV_LOG_INFO("INTERCOM: unknown subcmd '%s'", argv[1]);
        return -1;
    }
    return 0;
}

#endif /* CFG_BT_VOICE_RELAY */

/* ======================================================================
 * Shell 命令统一导出 (仅导出, 实现见上文 #ifdef RT_USING_FINSH 各 cmd_*)
 * ====================================================================== */
MSH_CMD_EXPORT(cmd_bt_scan_start,     bt scan start test);
MSH_CMD_EXPORT(cmd_bt_scan_stop,      bt scan stop test);
MSH_CMD_EXPORT(cmd_bt_get_name,       bt get local name);
MSH_CMD_EXPORT(cmd_bt_get_addr,       bt get local addr);
MSH_CMD_EXPORT(cmd_bt_status,         bt show connection status and rssi);
MSH_CMD_EXPORT(cmd_bt_rssi,           bt get classic(acl) rssi);
MSH_CMD_EXPORT(cmd_ble_rssi,          ble get remote rssi);
MSH_CMD_EXPORT(cmd_bt_conn_phone,     bt connect to phone by mac12);
MSH_CMD_EXPORT(cmd_bt_conn_ear1,      bt connect to earphone1 by mac12);
MSH_CMD_EXPORT(cmd_bt_conn_ear2,      bt connect to earphone2 by mac12);
MSH_CMD_EXPORT(cmd_bt_disconn,        bt disconnect by mac12);
MSH_CMD_EXPORT(cmd_bt_disconn_phone,  bt disconnect phone by mac12);
MSH_CMD_EXPORT(cmd_bt_disconn_ear1,   bt disconnect earphone1 by mac12);
MSH_CMD_EXPORT(cmd_bt_disconn_ear2,   bt disconnect earphone2 by mac12);
MSH_CMD_EXPORT(cmd_bt_disconn_cur,    bt disconnect current device);
MSH_CMD_EXPORT(cmd_bt_disconn_all,     bt disconnect all devices);
MSH_CMD_EXPORT(cmd_bt_play,      bt avrcp play music);
MSH_CMD_EXPORT(cmd_bt_pause,     bt avrcp pause music);
MSH_CMD_EXPORT(cmd_bt_stop,      bt avrcp stop music);
MSH_CMD_EXPORT(cmd_bt_prev,      bt avrcp previous track);
MSH_CMD_EXPORT(cmd_bt_next,      bt avrcp next track);
MSH_CMD_EXPORT(cmd_bt_set_vol,   bt avrcp set absolute volume 0~127);
MSH_CMD_EXPORT(cmd_bt_media,     bt show current media status);
MSH_CMD_EXPORT(cmd_bt_pair_list, bt list all paired devices);
MSH_CMD_EXPORT(cmd_bt_pair_del,  bt delete paired device by mac12);
MSH_CMD_EXPORT(cmd_bt_pair_clear,bt delete all paired devices);

#ifdef CFG_AV_SHARING
MSH_CMD_EXPORT(cmd_bt_music_relay, bt a2dp music relay phone->earphone);
#endif

#ifdef CFG_PBAP_CLT
MSH_CMD_EXPORT(cmd_bt_pbap_connect,  bt pbap step1: connect [mac12]);
MSH_CMD_EXPORT(cmd_bt_pbap_set,      bt pbap step2: set <pb|ich|och|mch|cch>);
MSH_CMD_EXPORT(cmd_bt_pbap_pull,     bt pbap step3: pull (print all at cmpl));
MSH_CMD_EXPORT(cmd_bt_pbap_disconn,  bt pbap disconnect);
MSH_CMD_EXPORT(cmd_bt_pbap_status,   bt pbap show status and cached list);
#endif

#ifdef CFG_BT_VOICE_RELAY
MSH_CMD_EXPORT(cmd_bt_hfp_dial,      bt hfp dial <number> to phone);
MSH_CMD_EXPORT(cmd_bt_hfp_redial,    bt hfp redial last number);
MSH_CMD_EXPORT(cmd_bt_hfp_answer,    bt hfp answer incoming call);
MSH_CMD_EXPORT(cmd_bt_hfp_hangup,    bt hfp hang up current call);
MSH_CMD_EXPORT(cmd_bt_hfp_dtmf,      bt hfp send dtmf <0-9*#>);
MSH_CMD_EXPORT(cmd_bt_hfp_speakvol,  bt hfp set speaker vol <0~15>);
MSH_CMD_EXPORT(cmd_bt_hfp_vr,        bt hfp voice recognition <0|1>);
MSH_CMD_EXPORT(cmd_bt_hfp_batt,      bt hfp report battery <0~100>);
MSH_CMD_EXPORT(cmd_bt_hfp_localnum,  bt hfp query local phone number);
MSH_CMD_EXPORT(cmd_bt_hfp_remotenum, bt hfp query remote phone number);
MSH_CMD_EXPORT(cmd_bt_hfp_callstatus,bt hfp query remote call status);
MSH_CMD_EXPORT(cmd_bt_hfp_status,    bt hfp show relay ctx (hf/ag/sco));
MSH_CMD_EXPORT(cmd_bt_hfp_audio_con, bt hfp manually open earphone SCO);
MSH_CMD_EXPORT(cmd_bt_hfp_audio_disc,bt hfp manually close earphone SCO);
MSH_CMD_EXPORT(cmd_intercom,         bt dual-earphone intercom: start/stop/status);
#endif

#endif /* RT_USING_FINSH */
