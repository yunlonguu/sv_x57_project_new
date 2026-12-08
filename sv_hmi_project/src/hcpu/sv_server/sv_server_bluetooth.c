/**
 * @file sv_server_bluetooth.c
 * @brief 蓝牙服务层实现 (命令转发 + 任务驱动 + 事件分发)
 * @date 2026-06-03
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_os.h"
#include "sv_server_bluetooth.h"
#include "sv_bsp_bluetooth.h"
#include "sv_bt_at_parse_lib.h"
#include "common_log.h"

#include <string.h>

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief 蓝牙服务层全局变量集合 (统一收纳本文件所有文件级变量, 便于管理查看)
 */
typedef struct {
    sv_bool_t                         s_server_bt_initialized;                    /* 服务层初始化标志 */
    sv_server_bluetooth_default_cfg_t s_cfg;                                      /* 当前生效的蓝牙配置(默认值→最终值) */
    sv_server_bt_state_t              s_state;                                    /* 状态机: 空闲/忙碌/错误(预留) */
    sv_bluetooth_cmd_type_t           s_wait_cmd;                                 /* 等待响应的命令(空闲时=SV_SERVER_BT_WAIT_CMD_NONE) */
    sv_uint32_t                       s_wait_start_tick;                          /* 等待起始时刻(tick, ms) */
    sv_uint32_t                       s_wait_timeout_ms;                          /* 本次等待的超时值(ms) */
    sv_thread_t                       s_bt_poll_task_handle;                      /* 蓝牙轮询任务句柄 */
    sv_bluetooth_event_callback_t     s_event_cb;                                 /* 事件回调(init时由App注册; 本层只做最小分发, 不缓存数据) */
    sv_uint8_t                        s_bt_poll_rx_buf[SV_BT_AT_PARSE_BUF_SIZE];  /* BSP读数据缓冲区(不得放任务栈) */
    sv_bt_ble_data_callback_t         s_ble_data_cb;                             /* BLE上行数据回调(App注册; 通道状态由HAL维护, 本层不重复记录) */
} s_bluetooth_var_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/**
 * @brief Server层默认命令表 (命令 → 超时时间 + 支持打断, 按枚举值直接寻址)
 * @note 表项类型 sv_server_bt_cmd_timeout_item_t 定义于 sever_common_bluetooth.h;
 *       本表即"定义的默认命令表", Server层默认配置的 cmd_timeout_map 指针
 *       默认指向本表, App 层可通过 sv_server_bluetooth_default_cfg_t.cmd_timeout_map
 *       传入自定义表覆盖 (自定义表同样按枚举值直接寻址)
 * @note 直接寻址: 数组下标 = 命令枚举值(sv_bluetooth_cmd_type_t), 查表 O(1);
 *       数组长度固定为 SV_BT_CMD_MAX, 枚举值 2/5/6 为历史删除命令, 槽位保持全 0
 *       (槽位无效判据: timeout_ms == 0, 查表时按未命中处理)
 * @note 超时按命令耗时量级分组给出推荐值 (查询/设置/媒体 2s, 数据/电话 3s,
 *       扫描/配对/对讲 5s, 连接 10s); 支持打断 1=忙碌时也允许下发(打断在途命令), 0=忙碌时拒绝下发
 * @note 本表取值均可在评审后按模组实测结果调整
 */
static const sv_server_bt_cmd_timeout_item_t s_default_cmd_timeout_map[SV_BT_CMD_MAX] = {
    /* ---------- 查询类 (快: 2s, 支持打断) ---------- */
    [SV_BT_CMD_QUERY_VERSION]        = { .cmd_type = SV_BT_CMD_QUERY_VERSION,        .timeout_ms = 2000U,  .allow_when_busy = 1U },
    [SV_BT_CMD_QUERY_MAC_BT]         = { .cmd_type = SV_BT_CMD_QUERY_MAC_BT,         .timeout_ms = 2000U,  .allow_when_busy = 1U },
    [SV_BT_CMD_QUERY_MAC_BLE]        = { .cmd_type = SV_BT_CMD_QUERY_MAC_BLE,        .timeout_ms = 2000U,  .allow_when_busy = 1U },
    [SV_BT_CMD_QUERY_NAME_BT]        = { .cmd_type = SV_BT_CMD_QUERY_NAME_BT,        .timeout_ms = 2000U,  .allow_when_busy = 1U },
    [SV_BT_CMD_QUERY_NAME_BLE]       = { .cmd_type = SV_BT_CMD_QUERY_NAME_BLE,       .timeout_ms = 2000U,  .allow_when_busy = 1U },

    /* ---------- 设置类 (2s, 支持打断) / 复位类 (2s, 不支持打断) ---------- */
    [SV_BT_CMD_SET_NAME]             = { .cmd_type = SV_BT_CMD_SET_NAME,             .timeout_ms = 2000U,  .allow_when_busy = 1U },
    [SV_BT_CMD_SOFT_RESET]           = { .cmd_type = SV_BT_CMD_SOFT_RESET,           .timeout_ms = 2000U,  .allow_when_busy = 0U },

    /* ---------- 扫描类 (5s; 启动不支持打断, 停止支持打断) ---------- */
    [SV_BT_CMD_START_SCAN]           = { .cmd_type = SV_BT_CMD_START_SCAN,           .timeout_ms = 5000U,  .allow_when_busy = 0U },
    [SV_BT_CMD_STOP_SCAN]            = { .cmd_type = SV_BT_CMD_STOP_SCAN,            .timeout_ms = 5000U,  .allow_when_busy = 1U },
    [SV_BT_CMD_START_SCAN_BT]        = { .cmd_type = SV_BT_CMD_START_SCAN_BT,        .timeout_ms = 5000U,  .allow_when_busy = 0U },
    [SV_BT_CMD_START_SCAN_BLE]       = { .cmd_type = SV_BT_CMD_START_SCAN_BLE,       .timeout_ms = 5000U,  .allow_when_busy = 0U },

    /* ---------- 数据发送 (3s, 支持打断) ---------- */
    [SV_BT_CMD_SEND_DATA]            = { .cmd_type = SV_BT_CMD_SEND_DATA,            .timeout_ms = 3000U,  .allow_when_busy = 1U },

    /* ---------- 连接类 (慢: 10s, 不支持打断) ---------- */
    [SV_BT_CMD_CONNECT_PHONE]        = { .cmd_type = SV_BT_CMD_CONNECT_PHONE,        .timeout_ms = 10000U, .allow_when_busy = 0U },
    [SV_BT_CMD_CONNECT_EARPHONE1]    = { .cmd_type = SV_BT_CMD_CONNECT_EARPHONE1,    .timeout_ms = 10000U, .allow_when_busy = 0U },
    [SV_BT_CMD_CONNECT_EARPHONE2]    = { .cmd_type = SV_BT_CMD_CONNECT_EARPHONE2,    .timeout_ms = 10000U, .allow_when_busy = 0U },

    /* ---------- 断开类 (5s, 支持打断) ---------- */
    [SV_BT_CMD_DISCONNECT_PHONE]     = { .cmd_type = SV_BT_CMD_DISCONNECT_PHONE,     .timeout_ms = 5000U,  .allow_when_busy = 1U },
    [SV_BT_CMD_DISCONNECT_EARPHONE1] = { .cmd_type = SV_BT_CMD_DISCONNECT_EARPHONE1, .timeout_ms = 5000U,  .allow_when_busy = 1U },
    [SV_BT_CMD_DISCONNECT_EARPHONE2] = { .cmd_type = SV_BT_CMD_DISCONNECT_EARPHONE2, .timeout_ms = 5000U,  .allow_when_busy = 1U },

    /* ---------- 配对管理 (5s; 查询支持打断, 清除/删除不支持) ---------- */
    [SV_BT_CMD_QUERY_BT_PAIR]        = { .cmd_type = SV_BT_CMD_QUERY_BT_PAIR,        .timeout_ms = 5000U,  .allow_when_busy = 1U },
    [SV_BT_CMD_CLEAR_BT_PAIR]        = { .cmd_type = SV_BT_CMD_CLEAR_BT_PAIR,        .timeout_ms = 5000U,  .allow_when_busy = 0U },
    [SV_BT_CMD_DELETE_BT_PAIR_DEV]   = { .cmd_type = SV_BT_CMD_DELETE_BT_PAIR_DEV,   .timeout_ms = 5000U,  .allow_when_busy = 0U },

    /* ---------- 媒体控制 (快: 2s, 支持打断) ---------- */
    [SV_BT_CMD_MEDIA_PREV]           = { .cmd_type = SV_BT_CMD_MEDIA_PREV,           .timeout_ms = 2000U,  .allow_when_busy = 1U },
    [SV_BT_CMD_MEDIA_NEXT]           = { .cmd_type = SV_BT_CMD_MEDIA_NEXT,           .timeout_ms = 2000U,  .allow_when_busy = 1U },
    [SV_BT_CMD_MEDIA_PLAY]           = { .cmd_type = SV_BT_CMD_MEDIA_PLAY,           .timeout_ms = 2000U,  .allow_when_busy = 1U },
    [SV_BT_CMD_MEDIA_PAUSE]          = { .cmd_type = SV_BT_CMD_MEDIA_PAUSE,          .timeout_ms = 2000U,  .allow_when_busy = 1U },

    /* ---------- 电话 (2~3s; 接听支持打断, 拨号不支持) ---------- */
    [SV_BT_CMD_PHONE_DIAL]           = { .cmd_type = SV_BT_CMD_PHONE_DIAL,           .timeout_ms = 3000U,  .allow_when_busy = 0U },
    [SV_BT_CMD_PHONE_ANSWER]         = { .cmd_type = SV_BT_CMD_PHONE_ANSWER,         .timeout_ms = 2000U,  .allow_when_busy = 1U },
    [SV_BT_CMD_HFP_DIAL]             = { .cmd_type = SV_BT_CMD_HFP_DIAL,             .timeout_ms = 3000U,  .allow_when_busy = 0U },

    /* ---------- PBAP 通讯录/通话记录 (3~5s; 停止上报支持打断, 其余不支持) ---------- */
    [SV_BT_CMD_PBAP_ACCESS]          = { .cmd_type = SV_BT_CMD_PBAP_ACCESS,          .timeout_ms = 5000U,  .allow_when_busy = 0U },
    [SV_BT_CMD_PBAP_DISCONNECT]      = { .cmd_type = SV_BT_CMD_PBAP_DISCONNECT,      .timeout_ms = 3000U,  .allow_when_busy = 1U },
    [SV_BT_CMD_QUERY_MISSED_CALL]    = { .cmd_type = SV_BT_CMD_QUERY_MISSED_CALL,    .timeout_ms = 5000U,  .allow_when_busy = 0U },
    [SV_BT_CMD_QUERY_ANSWERED_CALL]  = { .cmd_type = SV_BT_CMD_QUERY_ANSWERED_CALL,  .timeout_ms = 5000U,  .allow_when_busy = 0U },
    [SV_BT_CMD_QUERY_DIALED_CALL]    = { .cmd_type = SV_BT_CMD_QUERY_DIALED_CALL,    .timeout_ms = 5000U,  .allow_when_busy = 0U },
    [SV_BT_CMD_QUERY_ALL_CALL]       = { .cmd_type = SV_BT_CMD_QUERY_ALL_CALL,       .timeout_ms = 5000U,  .allow_when_busy = 0U },

    /* ---------- 双耳机对讲 (5s; 启动不支持打断, 停止支持打断) ---------- */
    [SV_BT_CMD_INTERCOM_START]       = { .cmd_type = SV_BT_CMD_INTERCOM_START,       .timeout_ms = 5000U,  .allow_when_busy = 0U },
    [SV_BT_CMD_INTERCOM_STOP]        = { .cmd_type = SV_BT_CMD_INTERCOM_STOP,        .timeout_ms = 5000U,  .allow_when_busy = 1U },

    /* [2] / [5] / [6]: 历史删除命令, 无对应枚举值 —— 槽位保持全 0 (timeout_ms=0 视为无效) */
};

/** @brief 蓝牙服务层全局变量 */
static s_bluetooth_var_t s_bluetooth_var = {
    .s_server_bt_initialized = SV_FALSE,
    .s_state                 = SV_SERVER_BT_STATE_IDLE,
    .s_wait_cmd              = SV_SERVER_BT_WAIT_CMD_NONE,
};

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

/* ---- 状态机与等待槽 ---- */

/**
 * @brief 在命令表中查找命令 (配置表优先, 未配置则回落到默认表)
 * @param cmd_type 命令类型 (输入)
 * @return 表项指针; 未命中返回 SV_NULL
 */
static const sv_server_bt_cmd_timeout_item_t *sv_server_bt_cmd_item_find(
    sv_bluetooth_cmd_type_t cmd_type);

/**
 * @brief 登记一次命令等待 (状态机: → 忙碌)
 * @param cmd_type   等待响应的命令 (输入)
 * @param timeout_ms 本次等待的超时值 (输入)
 */
static void sv_server_bt_wait_begin(sv_bluetooth_cmd_type_t cmd_type, sv_uint32_t timeout_ms);

/** @brief 结束一次命令等待 (状态机: → 空闲), 清等待槽 */
static void sv_server_bt_wait_clear(void);

/**
 * @brief 等待超时判定 (蓝牙任务周期调用, 两种承载形态共用)
 * @note 超时后: 清等待 → 状态回空闲 → 记日志 (不上报事件)
 */
static void sv_server_bt_wait_timeout_check(void);

/**
 * @brief 补报一条命令完成事件 (供旧等待被"抢占"时使用)
 * @param cmd_type 命令类型 (输入)
 * @param rtn_code 返回码 (输入: 0=成功, 负=错误码)
 */
static void sv_server_bt_report_cmd_done(sv_bluetooth_cmd_type_t cmd_type, sv_int8_t rtn_code);

/**
 * @brief 蓝牙轮询任务函数
 * @param argument 任务参数 (输入, 未使用)
 * @note 周期性做等待超时判定; 外挂模组路径下额外从BSP层读取数据并喂入AT解析库
 */
static void sv_server_bluetooth_task(void *argument);

/**
 * @brief Server层事件最小分发（由BSP/HAL/AT解析库调用）
 * @param event 事件数据指针 (输入, 单条事件)
 * @note 在底层上下文执行: 只处理 CMD_DONE 结束忙碌等待, 其余事件原样转交用户回调
 */
static void sv_server_bt_event_dispatch(sv_bluetooth_event_data_t *event);

/**
 * @brief BLE上行数据就绪内部回调 (由BSP/HAL层调用, 转交App注册的回调)
 * @param data 数据句柄指针 (输入, 含 cate_id 供上层区分业务)
 * @note 在BLE协议栈上下文执行: 仅做转发, 不做拷贝/显示;
 *       未注册App回调时直接丢弃(HAL 不缓冲, 无槽位可归还)
 */
static void sv_server_bt_ble_internal_callback(sv_bt_ble_data_t *data);

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 获取蓝牙模块默认配置
 * @return 默认配置指针, NULL表示获取失败
 * @note 从BSP层读取默认值并赋值到Server层结构体, 类型完全解耦
 * @note Server层算法配置同步填入默认值: cmd_timeout_map 指针默认指向文件内
 *       s_default_cmd_timeout_map 表头,
 *       App 层可在获取本默认配置后覆盖 cmd_timeout_map/cmd_timeout_count 再调用 init
 */
const sv_server_bluetooth_default_cfg_t *sv_server_bluetooth_get_default_cfg(void)
{
    const sv_bsp_bluetooth_default_cfg_t *bsp_cfg = sv_bsp_bluetooth_get_default_cfg();

    if (bsp_cfg == SV_NULL) {
        SV_LOG_INFO("[SV_BT] get_default_cfg FAILED: bsp default cfg is null");
        return SV_NULL;
    }

    (void)memset(&s_bluetooth_var.s_cfg, 0, sizeof(s_bluetooth_var.s_cfg));
    s_bluetooth_var.s_cfg.parm.bt_mode = bsp_cfg->parm.bt_mode;
    if (bsp_cfg->parm.bt_mode == SV_BT_MODE_MODULE) {
        /* 仅取模组类型: 链路参数由BSP层内部维护, Server层不感知 */
        s_bluetooth_var.s_cfg.parm.mode_cfg.module = (sv_bt_module_type_t)bsp_cfg->parm.mode_cfg.module;
    } else {
        s_bluetooth_var.s_cfg.parm.mode_cfg.chip.reserved = bsp_cfg->parm.mode_cfg.chip.reserved;
    }

    /* Server层算法配置: cmd_timeout_map 指针指向默认表表头 (App 可覆盖为自定义表) */
    s_bluetooth_var.s_cfg.cmd_timeout_map   = s_default_cmd_timeout_map;
    s_bluetooth_var.s_cfg.cmd_timeout_count = (sv_uint8_t)(sizeof(s_default_cmd_timeout_map) /
                                                           sizeof(s_default_cmd_timeout_map[0]));

    return &s_bluetooth_var.s_cfg;
}

/**
 * @brief 服务层蓝牙模块初始化
 * @param cfg 蓝牙配置指针 (输入, 可由get_default_cfg获取)
 * @return SV_BT_OK:成功, 其他:失败
 * @note 事件上报: 本层不缓存/不累积事件数据, init 时登记 cfg->event_cb,
 *       底层事件经 sv_server_bt_event_dispatch 最小分发后原样转交该回调
 * @note 步骤: 参数校验→已初始化检查→保存配置→组装BSP配置并init
 *       →按承载形态注册事件来源(转交用户回调)→创建轮询任务
 */
sv_bluetooth_err_t sv_server_bluetooth_init(const sv_server_bluetooth_default_cfg_t *cfg)
{
    sv_int32_t rtn_code;
    sv_bsp_bluetooth_default_cfg_t bsp_cfg;

    /* 参数检查 */
    if (cfg == SV_NULL) {
        SV_LOG_INFO("[SV_BT] init FAILED: cfg is null");
        return SV_BT_ERROR_PARAM;
    }

    /* 已初始化检查 */
    if (s_bluetooth_var.s_server_bt_initialized == SV_TRUE) {
        SV_LOG_INFO("[SV_BT] init skipped: already initialized");
        return SV_BT_OK;
    }

    /* 保存本次生效配置到全局, 供任务/命令处理等内部逻辑读取 */
    s_bluetooth_var.s_cfg = *cfg;

    /* 状态机复位: 初始为空闲, 等待槽清空 (重复 init 已被上方拦截) */
    sv_server_bt_wait_clear();

    /* ╔═══════════════════════════════════════════════════════════╗ */
    /* ║ 步骤1: 转换Server层配置为BSP层配置, 初始化BSP层           ║ */
    /* ╚═══════════════════════════════════════════════════════════╝ */
    /* 直接用本次下发的配置组装BSP层配置: 该配置本身即源自BSP默认值
       (sv_server_bluetooth_get_default_cfg 已读取BSP默认值), 无需再次获取;
       UART链路参数(波特率/数据位/停止位/校验/流控)由BSP层板级常量维护,
       不在配置结构体中透传, Server层不感知 */
    (void)memset(&bsp_cfg, 0, sizeof(bsp_cfg));
    bsp_cfg.parm = cfg->parm;

    rtn_code = sv_bsp_bluetooth_init(&bsp_cfg);
    if (rtn_code != SV_BT_OK) {
        SV_LOG_INFO("[SV_BT] init FAILED: bsp init ret=%d bt_mode=%d",
                    (int)rtn_code, (int)bsp_cfg.parm.bt_mode);
        return rtn_code;
    }

    /* ╔═══════════════════════════════════════════════════════════╗ */
    /* ║ 步骤2: 按承载形态注册事件来源 + 登记用户事件回调           ║ */
    /* ╚═══════════════════════════════════════════════════════════╝ */
    /* 本层不再缓存/累积事件数据: 只做"CMD_DONE 结束忙碌等待"这一件本层必须做的事,
       其余事件原样转发给 init 时注册的用户回调 (见 sv_server_bt_event_dispatch);
       外挂模组(AT指令模组): 事件由第三方AT解析库解析回包后回调上报;
       内置协议栈(板载芯片): 无解析库, 事件由BSP透传给HAL的SDK回调上报
       (承载形态取自本次生效配置 s_cfg, 与下发给BSP的配置一致) */
    s_bluetooth_var.s_event_cb = cfg->event_cb;
    if (s_bluetooth_var.s_event_cb == SV_NULL) {
        SV_LOG_INFO("[SV_BT] init WARN: event_cb is null, events will be dropped");
    }

    if (s_bluetooth_var.s_cfg.parm.bt_mode == SV_BT_MODE_MODULE) {
        sv_bt_at_parse_init_cfg_t parse_cfg = {
            .callback = sv_server_bt_event_dispatch,
        };
        sv_bt_at_parse_init(&parse_cfg);
    } else {
        sv_bsp_bluetooth_event_callback(sv_server_bt_event_dispatch);
        /* BLE上行数据通道: 仅内置协议栈形态支持; 登记本层内部回调,
         * HAL 收完整帧后经该回调把数据句柄上交(见 sv_server_bt_ble_internal_callback) */
        s_bluetooth_var.s_ble_data_cb = SV_NULL;
        sv_bsp_bluetooth_ble_data_callback(sv_server_bt_ble_internal_callback);
    }

    /* ╔═══════════════════════════════════════════════════════════╗ */
    /* ║ 步骤3: 创建蓝牙轮询任务                                    ║ */
    /* ╚═══════════════════════════════════════════════════════════╝ */
    {
        sv_thread_cfg_t bt_task_cfg = {
            .name       = "bt_poll_task",
            .entry      = sv_server_bluetooth_task,
            .arg        = SV_NULL,
            .stack_size = SV_SERVER_BT_TASK_STACK_SIZE,
            .priority   = SV_SERVER_BT_TASK_PRIORITY,
        };
        s_bluetooth_var.s_bt_poll_task_handle = sv_thread_create(&bt_task_cfg);
    }
    if (s_bluetooth_var.s_bt_poll_task_handle.handle == SV_OS_NULL) {
        SV_LOG_INFO("[SV_BT] init FAILED: create poll task failed (stack=%u prio=%u)",
                    (unsigned int)SV_SERVER_BT_TASK_STACK_SIZE,
                    (unsigned int)SV_SERVER_BT_TASK_PRIORITY);
        rtn_code = sv_bsp_bluetooth_deinit();
        if (rtn_code != SV_BT_OK) {
            SV_LOG_INFO("[SV_BT] init rollback: bsp deinit ret=%d", (int)rtn_code);
        }
        return SV_BT_ERROR;
    }
    sv_thread_startup(s_bluetooth_var.s_bt_poll_task_handle);

    s_bluetooth_var.s_server_bt_initialized = SV_TRUE;
    SV_LOG_INFO("[SV_BT] init OK bt_mode=%d", (int)s_bluetooth_var.s_cfg.parm.bt_mode);

    return SV_BT_OK;
}

/**
 * @brief 服务层蓝牙模块反初始化
 * @return SV_BT_OK:成功
 * @note 逆序清理: 停止任务→清除回调→BSP反初始化→清除标志
 */
sv_bluetooth_err_t sv_server_bluetooth_deinit(void)
{
    sv_int32_t rtn_code;    /* BSP反初始化返回值, 用于异常日志 */

    /* 未初始化检查 */
    if (s_bluetooth_var.s_server_bt_initialized == SV_FALSE) {
        SV_LOG_INFO("[SV_BT] deinit skipped: not initialized");
        return SV_BT_OK;
    }

    /* 停止轮询任务 */
    if (s_bluetooth_var.s_bt_poll_task_handle.handle != SV_OS_NULL) {
        sv_thread_delete(s_bluetooth_var.s_bt_poll_task_handle);
        s_bluetooth_var.s_bt_poll_task_handle.handle = SV_OS_NULL;
    }

    /* BSP反初始化 (失败不阻断Server层资源回收, 仅记录日志) */
    rtn_code = sv_bsp_bluetooth_deinit();
    if (rtn_code != SV_BT_OK) {
        SV_LOG_INFO("[SV_BT] deinit: bsp deinit ret=%d", (int)rtn_code);
    }

    /* BLE上行数据通道: 停止通道(清槽/复位状态) + 注销数据回调 + 清App回调 */
    (void)sv_bsp_bluetooth_ble_stop();
    sv_bsp_bluetooth_ble_data_callback(SV_NULL);
    s_bluetooth_var.s_ble_data_cb = SV_NULL;

    /* 注销事件回调 (事件已由BSP反初始化断开来源) */
    s_bluetooth_var.s_event_cb = SV_NULL;

    /* 状态机复位: 清等待槽并回到空闲, 避免残留忙碌态 */
    sv_server_bt_wait_clear();
    s_bluetooth_var.s_server_bt_initialized = SV_FALSE;
    SV_LOG_INFO("[SV_BT] deinit OK");

    return SV_BT_OK;
}

/* 注: 原"按命令清零本层累积缓冲区"函数 sv_server_clear_bluetooth_data() 已删除 ——
 *     Server 层不再累积数据; 累积数据的清零由维护方(如 HMI 数据层)在发起命令时自行处理。 */

/**
 * @brief 打印收到的蓝牙命令数据 (命令类型 + 参数字节)
 * @param cmd_cfg 命令配置指针 (输入, 调用方保证非空)
 * @return 无
 * @note  参数字节按 hex 打印, 最多 SV_SERVER_BT_LOG_DUMP_MAX_LEN 个字节,
 *        超出部分仅以 "..." 提示, 不展开打印
 */
static void sv_server_bt_log_cmd(const sv_bluetooth_cmd_cfg_t *cmd_cfg)
{
    static const char hex_tab[] = "0123456789ABCDEF";                   /* hex 字符表 */
    char              hex[SV_SERVER_BT_LOG_DUMP_MAX_LEN * 3U + 1U];     /* hex 文本缓冲(每字节2字符+1空格) */
    const sv_uint8_t *param = (const sv_uint8_t *)cmd_cfg->params.data; /* 参数字节视图, 仅用于打印 */
    sv_uint32_t       i;                                                /* 参数字节下标 */

    if ((param == SV_NULL) || (cmd_cfg->params.len == 0U)) {
        SV_LOG_INFO("[SV_BT] send cmd_type=%d params_len=%u data=(null)",
                    (int)cmd_cfg->cmd_type, (unsigned int)cmd_cfg->params.len);
        return;
    }

    for (i = 0U; (i < cmd_cfg->params.len) && (i < SV_SERVER_BT_LOG_DUMP_MAX_LEN); i++) {
        hex[i * 3U]      = hex_tab[(param[i] >> 4U) & 0x0FU];
        hex[i * 3U + 1U] = hex_tab[param[i] & 0x0FU];
        hex[i * 3U + 2U] = ' ';
    }
    hex[i * 3U] = '\0';

    SV_LOG_INFO("[SV_BT] send cmd_type=%d params_len=%u data=[%s]%s",
                (int)cmd_cfg->cmd_type,
                (unsigned int)cmd_cfg->params.len,
                hex,
                (cmd_cfg->params.len > SV_SERVER_BT_LOG_DUMP_MAX_LEN) ? "..." : "");
}

/**
 * @brief 发送蓝牙命令 (非阻塞, 透传到BSP层)
 * @param cmd_cfg 命令配置指针 (输入: cmd_type + 对应参数)
 * @return SV_BT_OK:下发成功并进入忙碌态 (执行结果由事件异步通知)
 * @return SV_BT_ERROR_BUSY:服务忙(有未完成命令)且该命令"不支持打断", 拒绝下发
 * @return SV_BT_ERROR_NOT_INIT:模块未初始化
 * @return SV_BT_ERROR_PARAM:参数无效
 * @note 状态机闸门: 空闲态或"忙碌且命令支持打断"才下发;
 *       忙碌且不支持打断时直接返回忙错误码, 不上报事件 (调用方需检查返回值)
 */
sv_bluetooth_err_t sv_server_bluetooth_send_cmd(const sv_bluetooth_cmd_cfg_t *cmd_cfg)
{
    const sv_server_bt_cmd_timeout_item_t *cmd_item;
    sv_uint32_t                            timeout_ms;
    sv_uint8_t                             allow_when_busy;
    sv_int32_t                             ret;

    /* 参数校验 */
    if (cmd_cfg == SV_NULL) {
        SV_LOG_INFO("[SV_BT] send_cmd FAILED: cmd_cfg is null");
        return SV_BT_ERROR_PARAM;
    }

    /* 未初始化检查 (前置: 未初始化时不再打印命令日志、不再清缓冲) */
    if (s_bluetooth_var.s_server_bt_initialized == SV_FALSE) {
        SV_LOG_INFO("[SV_BT] send cmd_type=%d FAILED: bluetooth not initialized "
                    "(check sv_server_bluetooth_init via app_bt_init / SV_MODULE_BT_ENABLE)",
                    (int)cmd_cfg->cmd_type);
        return SV_BT_ERROR_NOT_INIT;
    }

    /* 打印收到的命令数据, 便于联调排查 */
    sv_server_bt_log_cmd(cmd_cfg);

    /* 查命令表: 取该命令的「超时时间 / 支持打断」(未命中则用默认值) */
    cmd_item        = sv_server_bt_cmd_item_find(cmd_cfg->cmd_type);
    timeout_ms      = (cmd_item != SV_NULL) ? cmd_item->timeout_ms : SV_SERVER_BT_CMD_DEFAULT_TIMEOUT_MS;
    allow_when_busy = (cmd_item != SV_NULL) ? cmd_item->allow_when_busy : SV_SERVER_BT_CMD_DEFAULT_ALLOW_BUSY;
    if (cmd_item == SV_NULL) {
        SV_LOG_INFO("[SV_BT] send cmd_type=%d: no cmd table entry, use default (timeout=%ums, allow_busy=%u)",
                    (int)cmd_cfg->cmd_type, (unsigned int)timeout_ms, (unsigned int)allow_when_busy);
    }

    /* ---- 状态机闸门 ---- */
    if (s_bluetooth_var.s_state == SV_SERVER_BT_STATE_BUSY) {
        if (allow_when_busy == 0U) {
            /* 忙碌且不支持打断: 拒绝下发 —— 只返回错误码, 不上报事件
             * (调用方需自行检查返回值; 不产生"命令完成"事件) */
            SV_LOG_INFO("[SV_BT] send cmd_type=%d REJECTED: busy (waiting cmd=%d, timeout=%ums)",
                        (int)cmd_cfg->cmd_type,
                        (int)s_bluetooth_var.s_wait_cmd,
                        (unsigned int)s_bluetooth_var.s_wait_timeout_ms);
            return SV_BT_ERROR_BUSY;
        } else {
            /* 支持打断: 旧等待按"被抢占"结束(复用超时返回码), 随后由新命令接管 */
            SV_LOG_INFO("[SV_BT] send cmd_type=%d INTERRUPT: preempt waiting cmd=%d",
                        (int)cmd_cfg->cmd_type, (int)s_bluetooth_var.s_wait_cmd);
            sv_server_bt_report_cmd_done(s_bluetooth_var.s_wait_cmd, (sv_int8_t)SV_BT_ERROR_TIMEOUT);
            sv_server_bt_wait_clear();
        }
    } else if (s_bluetooth_var.s_state == SV_SERVER_BT_STATE_ERROR) {
        /* 错误态(预留): 当前策略为拒绝下发 —— 只返回错误码, 不上报事件 */
        SV_LOG_INFO("[SV_BT] send cmd_type=%d REJECTED: state=ERROR (reserved)",
                    (int)cmd_cfg->cmd_type);
        return SV_BT_ERROR;
    } else {
        /* 空闲态: 无在途命令需结束, 无需额外处理, 直接向下走到BSP下发 */
    }

    /* 透传到BSP层 */
    ret = sv_bsp_bluetooth_send_cmd(cmd_cfg);
    if (ret != SV_BT_OK) {
        SV_LOG_INFO("[SV_BT] send cmd_type=%d FAILED: bsp ret=%d", (int)cmd_cfg->cmd_type, (int)ret);
        /* 下发失败: 不登记等待, 状态保持不变 (是否转错误态为预留策略) */
        return ret;
    }

    /* 按承载形态登记等待 (状态→忙碌) 并决定是否登记第三方解析库期望 */
    if (s_bluetooth_var.s_cfg.parm.bt_mode == SV_BT_MODE_MODULE) {
        /* 外挂模组: 登记本层等待 + 告知解析库"期望此命令的响应"
         * (解析库内部同样会判超时, 与本层任务超时判定互为兜底) */
        sv_bt_at_parse_event_cfg_t event_cfg = {
            .cmd_type   = cmd_cfg->cmd_type,
            .timeout_ms = timeout_ms,
        };

        sv_server_bt_wait_begin(cmd_cfg->cmd_type, timeout_ms);
        sv_bt_add_at_parse_event(&event_cfg);
    } else {
        /* 内置协议栈: 无解析库, 只登记本层等待;
         * 命令完成只由"事件回调或蓝牙任务周期超时"决定 */
        sv_server_bt_wait_begin(cmd_cfg->cmd_type, timeout_ms);
    }

    return SV_BT_OK;
}

/**
 * @brief 检查服务层蓝牙模块是否已初始化
 * @return SV_TRUE:已初始化, SV_FALSE:未初始化
 */
sv_bool_t sv_server_bluetooth_check_state(void)
{
    return s_bluetooth_var.s_server_bt_initialized;
}

/* 注: 事件队列读取接口 sv_server_bluetooth_read_msg() 已删除 ——
 *     事件改为经 init 时注册的 cfg->event_cb 回调直接上报。 */

/* ======================================================================
 * BLE 上行数据通道 (已接入: cate_id 0x01 SOL2.0 投屏命令)
 *   链路: HAL(收完整帧/不缓冲) → BSP(纯透传) → Server(本层回调分发)
 *         → App/HMI(按 cate_id 区分业务; LVGL 等平台类型只留在 App 侧)
 *   取数据只有"注册回调(推送)"一条路径; 通道状态由 HAL 单一维护, 本层不重复记录
 * ====================================================================== */

/**
 * @brief 注册BLE上行数据就绪回调 (整帧推送)
 * @param cb 数据回调函数指针 (输入, 传SV_NULL可注销)
 * @return SV_BT_OK:成功, SV_BT_ERROR_NOT_INIT:模块未初始化
 */
sv_bluetooth_err_t sv_server_bluetooth_ble_reg_data_cb(sv_bt_ble_data_callback_t cb)
{
    if (s_bluetooth_var.s_server_bt_initialized == SV_FALSE) {
        SV_LOG_INFO("[SV_BT] ble_reg_data_cb FAILED: not initialized");
        return SV_BT_ERROR_NOT_INIT;
    }

    s_bluetooth_var.s_ble_data_cb = cb;
    SV_LOG_INFO("[SV_BT] ble data callback=%p", (void *)cb);

    return SV_BT_OK;
}

/**
 * @brief 启动BLE上行数据通道 (透传BSP/HAL)
 * @return SV_BT_OK:成功
 * @return SV_BT_ERROR_NOT_INIT:模块未初始化
 * @return SV_BT_ERROR_PARAM:当前承载形态不支持
 * @return SV_BT_ERROR_NOT_SUPPORT:未支持(预留占位)
 * @note BLE上行数据依赖片内协议栈, 仅内置形态(SV_BT_MODE_CHIP)支持;
 *       外挂AT模组形态无该能力, 直接拒绝
 */
sv_bluetooth_err_t sv_server_bluetooth_ble_start(void)
{
    if (s_bluetooth_var.s_server_bt_initialized == SV_FALSE) {
        SV_LOG_INFO("[SV_BT] ble_start FAILED: not initialized");
        return SV_BT_ERROR_NOT_INIT;
    }

    if (s_bluetooth_var.s_cfg.parm.bt_mode != SV_BT_MODE_CHIP) {
        SV_LOG_INFO("[SV_BT] ble_start FAILED: bt_mode=%d not support (BLE data needs CHIP mode)",
                    (int)s_bluetooth_var.s_cfg.parm.bt_mode);
        return SV_BT_ERROR_PARAM;
    }

    return sv_bsp_bluetooth_ble_start();
}

/**
 * @brief 停止BLE上行数据通道 (透传BSP/HAL)
 * @return SV_BT_OK:成功, SV_BT_ERROR_NOT_INIT:模块未初始化
 */
sv_bluetooth_err_t sv_server_bluetooth_ble_stop(void)
{
    if (s_bluetooth_var.s_server_bt_initialized == SV_FALSE) {
        SV_LOG_INFO("[SV_BT] ble_stop FAILED: not initialized");
        return SV_BT_ERROR_NOT_INIT;
    }

    return sv_bsp_bluetooth_ble_stop();
}

/**
 * @brief BLE下行发送数据到手机 (透传BSP/HAL)
 * @param[in] data 待发送数据指针 (输入, 不可为SV_NULL)
 *                 首字节为 cate_id (业务通道), 其后为业务负载, 由调用方自行组装
 * @param[in] len  数据总长度(字节, 含首字节 cate_id, 范围 2 ~ SV_BT_BLE_DATA_MAX_LEN+1)
 * @return SV_BT_OK:成功 (已交给协议栈, 送达结果无回调)
 * @return SV_BT_ERROR_NOT_INIT:模块未初始化
 * @return SV_BT_ERROR_PARAM:参数无效 / 当前承载形态不支持
 * @return SV_BT_ERROR_NOT_CONNECTED:BLE未连接
 * @return SV_BT_ERROR_SEND_FAILED:协议栈写入失败
 * @note BLE下行数据依赖片内协议栈, 仅内置形态(SV_BT_MODE_CHIP)支持;
 *       外挂AT模组形态无该能力, 直接拒绝
 * @note 本层不缓存数据; 未连接时返回失败, 是否重发由调用方决定
 */
sv_bluetooth_err_t sv_server_bluetooth_ble_send(const sv_uint8_t *data,
                                                sv_uint32_t len)
{
    if (s_bluetooth_var.s_server_bt_initialized == SV_FALSE) {
        SV_LOG_INFO("[SV_BT] ble_send FAILED: not initialized");
        return SV_BT_ERROR_NOT_INIT;
    }

    if (s_bluetooth_var.s_cfg.parm.bt_mode != SV_BT_MODE_CHIP) {
        SV_LOG_INFO("[SV_BT] ble_send FAILED: bt_mode=%d not support (BLE data needs CHIP mode)",
                    (int)s_bluetooth_var.s_cfg.parm.bt_mode);
        return SV_BT_ERROR_PARAM;
    }

    return sv_bsp_bluetooth_ble_send(data, len);
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */

/**
 * @brief 在命令表中查找命令 (配置表优先, 未配置或槽位无效则回落到默认表)
 * @param cmd_type 命令类型 (输入)
 * @return 表项指针; 未命中返回 SV_NULL
 * @note 直接寻址: 表下标 = 命令枚举值, 查表 O(1), 不做线性遍历;
 *       自定义表长度需 >= SV_BT_CMD_MAX, 超出长度的下标自动回落到默认表
 * @note 槽位有效性判据: timeout_ms != 0 (历史删除命令槽位为全 0)
 */
static const sv_server_bt_cmd_timeout_item_t *sv_server_bt_cmd_item_find(sv_bluetooth_cmd_type_t cmd_type)
{
    const sv_server_bt_cmd_timeout_item_t *map     = s_bluetooth_var.s_cfg.cmd_timeout_map;
    sv_uint8_t                             map_cnt = s_bluetooth_var.s_cfg.cmd_timeout_count;
    sv_uint32_t                            idx     = (sv_uint32_t)cmd_type;

    /* 1) 配置表: 下标需在表长度内, 且槽位有效 */
    if ((map != SV_NULL) && (idx < (sv_uint32_t)map_cnt) && (map[idx].timeout_ms != 0U)) {
        return &map[idx];
    }

    /* 2) 回落到默认表 (同样按枚举值直接寻址) */
    if ((idx < (sv_uint32_t)SV_BT_CMD_MAX) && (s_default_cmd_timeout_map[idx].timeout_ms != 0U)) {
        return &s_default_cmd_timeout_map[idx];
    }

    return SV_NULL;
}

/**
 * @brief 登记一次命令等待 (状态机: → 忙碌)
 * @param cmd_type   等待响应的命令 (输入)
 * @param timeout_ms 本次等待的超时值 (输入)
 * @note 等待槽为单槽; 调用前旧等待必须已结束(下发被拒/被抢占路径已处理)
 */
static void sv_server_bt_wait_begin(sv_bluetooth_cmd_type_t cmd_type, sv_uint32_t timeout_ms)
{
    s_bluetooth_var.s_wait_cmd        = cmd_type;
    s_bluetooth_var.s_wait_timeout_ms = timeout_ms;
    s_bluetooth_var.s_wait_start_tick = (sv_uint32_t)sv_os_get_tick();
    s_bluetooth_var.s_state           = SV_SERVER_BT_STATE_BUSY;

    SV_LOG_INFO("[SV_BT] state IDLE -> BUSY (cmd=%d, timeout=%ums)",
                (int)cmd_type, (unsigned int)timeout_ms);
}

/**
 * @brief 结束一次命令等待 (状态机: → 空闲), 清等待槽
 */
static void sv_server_bt_wait_clear(void)
{
    if (s_bluetooth_var.s_state == SV_SERVER_BT_STATE_BUSY) {
        SV_LOG_INFO("[SV_BT] state BUSY -> IDLE (cmd=%d)",
                    (int)s_bluetooth_var.s_wait_cmd);
    }

    s_bluetooth_var.s_wait_cmd        = SV_SERVER_BT_WAIT_CMD_NONE;
    s_bluetooth_var.s_wait_timeout_ms = 0U;
    s_bluetooth_var.s_wait_start_tick = 0U;
    s_bluetooth_var.s_state           = SV_SERVER_BT_STATE_IDLE;
}

/**
 * @brief 等待超时判定 (蓝牙任务周期调用, 两种承载形态共用)
 * @note 外挂模组路径: 以解析库内部超时为主, 本判定兜底"链路无数据时解析库不检查"的场景;
 *       内置协议栈路径: 本判定是唯一的超时来源
 * @note 超时仅"清等待 + 记日志", 不上报事件 (命令完成事件只由真实响应产生)
 */
static void sv_server_bt_wait_timeout_check(void)
{
    sv_uint32_t elapsed;

    if (s_bluetooth_var.s_state != SV_SERVER_BT_STATE_BUSY) {
        return;
    }

    if (s_bluetooth_var.s_wait_timeout_ms == 0U) {
        return;
    }

    elapsed = (sv_uint32_t)sv_os_get_tickdiff((unsigned long int)sv_os_get_tick(),
                                              (unsigned long int)s_bluetooth_var.s_wait_start_tick);
    if (elapsed < s_bluetooth_var.s_wait_timeout_ms) {
        return;
    }

    /* 超时: 只结束等待(状态回空闲)并记录日志, 不上报事件;
     * 命令完成事件仅由真实响应(SDK事件 / 解析库回包)产生 */
    SV_LOG_INFO("[SV_BT] wait TIMEOUT: cmd=%d, elapsed=%ums (limit=%ums)",
                (int)s_bluetooth_var.s_wait_cmd,
                (unsigned int)elapsed,
                (unsigned int)s_bluetooth_var.s_wait_timeout_ms);

    sv_server_bt_wait_clear();
}

/**
 * @brief 补报一条命令完成事件 (供旧等待被"抢占"时使用)
 * @param cmd_type 命令类型 (输入)
 * @param rtn_code 返回码 (输入: 0=成功, 负=错误码)
 * @note 复用本层最小分发上报(顺带结束等待: 若该命令正是当前等待的命令, 状态回空闲)
 */
static void sv_server_bt_report_cmd_done(sv_bluetooth_cmd_type_t cmd_type, sv_int8_t rtn_code)
{
    sv_bluetooth_event_data_t event;

    (void)memset(&event, 0, sizeof(event));
    event.event                   = SV_BT_EVENT_CMD_DONE;
    event.data.cmd_done.cmd_type  = cmd_type;
    event.data.cmd_done.rtn_code  = rtn_code;
    event.data.cmd_done.resp_data = SV_NULL;
    event.data.cmd_done.resp_len  = 0U;

    sv_server_bt_event_dispatch(&event);
}

/**
 * @brief 蓝牙轮询任务函数
 * @param argument 任务参数 (输入, 未使用)
 * @note 周期性做等待超时判定(两种承载形态共用);
 *       外挂模组路径下额外从BSP层读取数据并喂入AT解析库, 永不退出
 * @note 读取缓冲区为文件内静态变量 s_bluetooth_var.s_bt_poll_rx_buf, 避免大数组占用任务栈
 */
static void sv_server_bluetooth_task(void *argument)
{
    (void)argument;
    while (1) {
        /* 周期性延时 */
        sv_os_delay_ms(SV_SERVER_BT_POLL_INTERVAL_MS);

        /* 按承载形态处理本轮任务: 等待超时判定 + 上行数据搬运 */
        if (s_bluetooth_var.s_cfg.parm.bt_mode == SV_BT_MODE_MODULE) {
            /* 外挂模组: 超时判定 (与解析库内部判定互为兜底) + 读串口喂入AT解析库 */
            sv_int32_t rx_len;

            sv_server_bt_wait_timeout_check();

            rx_len = sv_bsp_bluetooth_read(s_bluetooth_var.s_bt_poll_rx_buf,
                                           sizeof(s_bluetooth_var.s_bt_poll_rx_buf));
            if (rx_len > 0) {
                sv_bt_at_parse_feed(s_bluetooth_var.s_bt_poll_rx_buf, (sv_uint32_t)rx_len);
            } else if (rx_len < 0) {
                /* BSP读失败: 记录错误码, 避免静默丢数据 (rx_len == 0 为无数据, 正常不打印) */
                SV_LOG_INFO("[SV_BT] poll read FAILED: bsp ret=%d", (int)rx_len);
            }
        } else {
            /* 内置协议栈: 无解析库, 超时判定即本层唯一的命令结束来源;
             * 事件由SDK回调直接入队, 本任务无需搬运串口数据 */
            sv_server_bt_wait_timeout_check();
        }
    }
}

/**
 * @brief Server层事件最小分发 (由BSP/HAL/AT解析库回调)
 * @param event 事件数据指针 (输入, 单条事件; 指针仅在本次回调内有效)
 * @note 本层不缓存/不累积任何事件数据:
 *       1) 只处理本层状态机必需的一项 —— CMD_DONE 结束当前忙碌等待;
 *       2) 其余事件原样转交给 init 时注册的用户回调 s_event_cb
 * @note 运行在底层上下文(内置协议栈: BLE协议栈上下文), 只做轻量分发;
 *       数据累积由上层(如 HMI 数据层)自行维护
 */
static void sv_server_bt_event_dispatch(sv_bluetooth_event_data_t *event)
{
    if (event == SV_NULL) {
        SV_LOG_INFO("[SV_BT] dispatch FAILED: event is null");
        return;
    }

    /* ---- 本层状态机: 命令真正完成时结束忙碌等待 ----
     * 仅当"完成的正是当前等待的命令"时才清, 避免下发被拒/被抢占后的补报事件误清 */
    if (event->event == SV_BT_EVENT_CMD_DONE) {
        if ((s_bluetooth_var.s_state == SV_SERVER_BT_STATE_BUSY) &&
            (s_bluetooth_var.s_wait_cmd == event->data.cmd_done.cmd_type)) {
            SV_LOG_INFO("[SV_BT] cmd DONE: cmd=%d, rtn=%d",
                        (int)event->data.cmd_done.cmd_type,
                        (int)event->data.cmd_done.rtn_code);
            sv_server_bt_wait_clear();
        }
    }

    /* ---- 事件原样上报上层(App注册的回调) ---- */
    if (s_bluetooth_var.s_event_cb != SV_NULL) {
        s_bluetooth_var.s_event_cb(event);
    } else {
        SV_LOG_INFO("[SV_BT] dispatch DROP event=%d: no user callback", (int)event->event);
    }
}

/**
 * @brief BLE上行数据就绪内部回调 (由BSP/HAL层调用, 转交App注册的回调)
 * @param data 数据句柄指针 (输入, 数据仅在本次回调内有效; 含 cate_id)
 * @note 在BLE协议栈上下文中执行: 仅做转发, 不做拷贝/显示/阻塞操作
 * @note 未注册App回调时数据无人消费, 直接丢弃(HAL 不缓冲, 无槽位可归还)
 */
static void sv_server_bt_ble_internal_callback(sv_bt_ble_data_t *data)
{
    if (data == SV_NULL) {
        SV_LOG_INFO("[SV_BT] ble data cb FAILED: data is null");
        return;
    }

    if (s_bluetooth_var.s_ble_data_cb == SV_NULL) {
        SV_LOG_INFO("[SV_BT] ble data dropped: no user callback");
        return;
    }

    s_bluetooth_var.s_ble_data_cb(data);
}
