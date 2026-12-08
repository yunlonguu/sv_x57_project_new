/**
 * @file sv_server.c
 * @brief 服务层总入口实现
 * @date 2026-09-11
 *
 * @note 本文件负责 Server 层整体生命周期管理:
 *       sv_server_init()   : 初始化各子模块服务层, 创建必要的后台任务/资源
 *       sv_server_deinit() : 反初始化, 释放资源
 *       其余子模块 (can/uart/adc/...) 的具体接口见各自的 sv_server_xxx.c
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_server.h"
#include "common_log.h"
#include "common_typedefs.h"
#include "sv_os.h"
#include "sv_server_uart.h"
#include "sv_server_adc.h"
#include "sv_server_io_in.h"
#include "sv_server_pulse_in.h"
#include <string.h>

/* 注: 本模块对外宏 (SV_SERVER_TASK_STACK_SIZE / SV_SERVER_TASK_PRIORITY /
 *     SV_SERVER_TASK_PERIOD_MS / SV_SERVER_MAX_TASKS) 统一在 sv_server.h 中定义 */

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief 空闲任务回调 (空实现, 前置声明供映射表引用) */
static void sv_server_free_task(sv_uint32_t period);

/** @brief 任务枚举 → 周期回调映射表 (下标 = sv_server_task_id_t, 顺序须与枚举一致;
 *         表项数 = SV_SERVER_TASK_MAX = SV_SERVER_MAX_TASKS = 8) */
static void (* const s_sv_server_task_map[SV_SERVER_TASK_MAX])(sv_uint32_t period) = {
    sv_server_adc_task,        /* SV_SERVER_TASK_ADC      */
    sv_server_uart_task,       /* SV_SERVER_TASK_UART     */
    sv_server_io_in_task,      /* SV_SERVER_TASK_IO_IN    */
    sv_server_pulse_in_task,   /* SV_SERVER_TASK_PULSE_IN */
    sv_server_free_task,       /* SV_SERVER_TASK_FREE     */
    sv_server_free_task,       /* SV_SERVER_TASK_FREE1    */
    sv_server_free_task,       /* SV_SERVER_TASK_FREE2    */
    sv_server_free_task,       /* SV_SERVER_TASK_FREE3    */
};

/** @brief 单条调度项 */
typedef struct {
    sv_bool_t              used;       /* 是否已注册 */
    sv_uint32_t            divisor;    /* period_ms  / SV_SERVER_TASK_PERIOD_MS */
    sv_uint32_t            phase;      /* delay_ms   / SV_SERVER_TASK_PERIOD_MS  */
    sv_uint32_t            period_ms;  /* 派发时回传给 cb 的周期 */
    void                 (*cb)(sv_uint32_t period);
} s_sv_server_sched_item_t;

/** @brief 调度注册表 */
static s_sv_server_sched_item_t s_sv_server_sched_tbl[SV_SERVER_MAX_TASKS];

/** @brief 已注册项数 (尾插游标) */
static sv_uint32_t s_sv_server_sched_count = 0U;

/** @brief 服务层整体内部状态 */
typedef struct {
    sv_bool_t     initialized;   /* 是否已初始化 */
    sv_thread_t   thread;         /* 服务层管理线程句柄 */
    sv_uint32_t   sched_tick;     /* 调度 tick 计数, 每 SV_SERVER_TASK_PERIOD_MS 自增 1 (1ms) */
} s_sv_server_ctx_t;

static s_sv_server_ctx_t s_sv_server_ctx;

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

static void sv_server_task(void *argument);
static void sv_server_sched_dispatch(void);
static sv_err_t sv_server_sched_register(void (*cb)(sv_uint32_t period),
                                         sv_uint32_t period_ms,
                                         sv_uint32_t delay_ms);

/* ======================================================================
 * 私有函数实现 (Private Functions)
 * ====================================================================== */

/**
 * @brief 空闲任务 (空实现)
 * @param[in] period 调度周期 (ms), 由调度器派发时回传; 当前未使用
 * @note 空任务, 用于注册一个不做事/预留给自定义逻辑的调度槽位;
 *       注册方式: sv_server_task_add(SV_SERVER_TASK_FREE, period_ms, delay_ms)
 */
static void sv_server_free_task(sv_uint32_t period)
{
    (void)period;
    /* TODO: 用户自定义逻辑 (当前为空任务) */
}

/**
 * @brief 推进调度节拍并派发满足条件的回调
 * @note 每调用一次: sched_tick +1 (接近 UINT32_MAX 时回绕防越界), 遍历注册表,
 *       对满足 (tick+phase)%divisor==0 的已注册槽位调用其回调并回传 period_ms
 */
static void sv_server_sched_dispatch(void)
{
    sv_uint32_t i;

    /* 单调 tick 计数, 每轮 +1; 到达 UINT32_MAX 时回绕到 0 防止无符号越界 */
    if (s_sv_server_ctx.sched_tick >= 0xFFFFFFFFU) {
        s_sv_server_ctx.sched_tick = 0U;
    } else {
        s_sv_server_ctx.sched_tick++;
    }

    /* 遍历注册表, 满足 (tick+phase) % divisor == 0 的槽位派发回调 */
    for (i = 0U; i < s_sv_server_sched_count; i++) {
        if (s_sv_server_sched_tbl[i].used != SV_TRUE) {
            continue;
        }
        if ((s_sv_server_ctx.sched_tick + s_sv_server_sched_tbl[i].phase)
            % s_sv_server_sched_tbl[i].divisor == 0U) {
            s_sv_server_sched_tbl[i].cb(s_sv_server_sched_tbl[i].period_ms);
        }
    }
}

/**
 * @brief 服务层管理线程入口
 * @note  TODO: 实现具体的后台轮询/管理逻辑
 */
static void sv_server_task(void *argument)
{
    (void)argument;
    SV_LOG_INFO("[SERVER] task started");

    for (;;) {
        /* 推进调度节拍并派发注册回调 */
        sv_server_sched_dispatch();

        /* TODO: 后台轮询/管理逻辑 */
        sv_os_delay_ms(SV_SERVER_TASK_PERIOD_MS);
    }
}

/**
 * @brief 注册周期性调度回调 (尾插至注册表, 内部接口)
 * @param[in] cb        任务回调函数指针
 * @param[in] period_ms 调度周期 (ms)
 * @param[in] delay_ms  首次相位偏移 (ms)
 * @return SV_OK: 注册成功; 其他: 参数非法 / 表满
 * @note  period_ms/delay_ms 须为 SV_SERVER_TASK_PERIOD_MS 整数倍
 */
static sv_err_t sv_server_sched_register(void (*cb)(sv_uint32_t period),
                                         sv_uint32_t period_ms,
                                         sv_uint32_t delay_ms)
{
    s_sv_server_sched_item_t *item;

    if (cb == SV_NULL) {
        SV_LOG_INFO("[SERVER] sched_register fail: cb is NULL");
        return SV_ERROR;
    }
    if ((period_ms == 0U) || (period_ms % SV_SERVER_TASK_PERIOD_MS != 0U)) {
        SV_LOG_INFO("[SERVER] sched_register fail: period %u invalid", period_ms);
        return SV_ERROR;
    }
    if (delay_ms % SV_SERVER_TASK_PERIOD_MS != 0U) {
        SV_LOG_INFO("[SERVER] sched_register fail: delay %u invalid", delay_ms);
        return SV_ERROR;
    }
    if (s_sv_server_sched_count >= SV_SERVER_MAX_TASKS) {
        SV_LOG_INFO("[SERVER] sched_register fail: table full");
        return SV_ERROR;
    }

    item = &s_sv_server_sched_tbl[s_sv_server_sched_count];
    item->used      = SV_TRUE;
    item->divisor   = period_ms / SV_SERVER_TASK_PERIOD_MS;
    item->phase     = delay_ms  / SV_SERVER_TASK_PERIOD_MS;
    item->period_ms = period_ms;
    item->cb        = cb;
    s_sv_server_sched_count++;

    return SV_OK;
}

/* ======================================================================
 * 公共函数实现 (Public Functions)
 * ====================================================================== */

/**
 * @brief 注册一个外设周期任务到统一调度器 (用户接口)
 * @param[in] task      外设任务枚举 (sv_server_task_id_t)
 * @param[in] period_ms 调度周期 (ms), 须为基准节拍 SV_SERVER_TASK_PERIOD_MS(1ms) 的整数倍
 * @param[in] delay_ms  首次相位偏移 (ms), 须为基准节拍整数倍, 用于错峰
 * @return SV_OK: 注册成功; 其他: 枚举非法 / 参数非法 / 注册表满
 * @note 内部按枚举查 s_sv_server_task_map 得到实际回调, 调用方无需传函数指针;
 *       建议在 sv_server_init() 之后、系统启动阶段一次性注册
 */
sv_err_t sv_server_task_add(sv_server_task_id_t task,
                            sv_uint32_t period_ms,
                            sv_uint32_t delay_ms)
{
    if ((sv_uint32_t)task >= (sv_uint32_t)SV_SERVER_TASK_MAX) {
        SV_LOG_INFO("[SERVER] task_add fail: task id %d invalid", (int)task);
        return SV_ERROR;
    }

    return sv_server_sched_register(s_sv_server_task_map[task], period_ms, delay_ms);
}

/**
 * @brief 初始化服务层
 * @return SV_OK: 成功, 其他: 失败
 * @note 依次初始化各子模块服务层并创建后台任务, 当前为 TODO 骨架;
 *       周期任务由用户调用 sv_server_task_add() 注册, 本函数不再自行注册
 */
sv_err_t sv_server_init(void)
{
    sv_thread_cfg_t t_cfg;

    if (s_sv_server_ctx.initialized == SV_TRUE) {
        return SV_OK;
    }

    /* 复位调度状态与注册表, 防止重复初始化叠加重复项 */
    s_sv_server_ctx.sched_tick = 0U;
    s_sv_server_sched_count = 0U;
    (void)memset(&s_sv_server_sched_tbl, 0, sizeof(s_sv_server_sched_tbl));

    /* TODO: 依次调用各子模块服务层初始化, 例如:
     *   sv_server_can_init();
     *   sv_server_uart_init();
     *   sv_server_adc_init();
     *   ...
     */

    /* 周期任务不再由本函数注册, 由用户按需调用 sv_server_task_add(枚举, 周期, 偏差),
     * 例如 (偏差取不同值实现错峰):
     *   sv_server_task_add(SV_SERVER_TASK_UART,     SV_SERVER_UART_PERIOD_MS,            0U);
     *   sv_server_task_add(SV_SERVER_TASK_ADC,      SV_SERVER_ADC_PERIOD_MS,             3U);
     *   sv_server_task_add(SV_SERVER_TASK_IO_IN,    SV_SERVER_IO_IN_PERIOD_MS,           5U);
     *   sv_server_task_add(SV_SERVER_TASK_PULSE_IN, SV_SERVER_PULSE_IN_POLL_INTERVAL_MS, 7U);
     */

    /* 创建服务层管理线程 */
    (void)memset(&t_cfg, 0, sizeof(t_cfg));
    t_cfg.name       = "SvSvr";
    t_cfg.stack_size = SV_SERVER_TASK_STACK_SIZE;
    t_cfg.priority   = SV_SERVER_TASK_PRIORITY;
    t_cfg.entry      = sv_server_task;
    t_cfg.arg        = SV_NULL;
    s_sv_server_ctx.thread = sv_thread_create(&t_cfg);
    if (s_sv_server_ctx.thread.handle == SV_NULL) {
        SV_LOG_INFO("[SERVER] thread create failed");
        return SV_ERROR;
    }
    (void)sv_thread_startup(s_sv_server_ctx.thread);

    s_sv_server_ctx.initialized = SV_TRUE;
    SV_LOG_INFO("[SERVER] init OK");
    return SV_OK;
}

/**
 * @brief 反初始化服务层
 * @return SV_OK: 成功
 * @note 释放资源、停止后台任务, 当前为 TODO 骨架
 */
sv_err_t sv_server_deinit(void)
{
    if (s_sv_server_ctx.initialized == SV_FALSE) {
        return SV_OK;
    }

    /* TODO: 依次调用各子模块服务层反初始化, 例如:
     *   sv_server_can_deinit();
     *   sv_server_uart_deinit();
     *   sv_server_adc_deinit();
     *   ...
     */

    /* 删除服务层管理线程 */
    if (s_sv_server_ctx.thread.handle != SV_NULL) {
        (void)sv_thread_delete(s_sv_server_ctx.thread);
        s_sv_server_ctx.thread.handle = SV_NULL;
    }

    /* 复位调度表, 便于后续重新 init 时干净注册 */
    s_sv_server_ctx.sched_tick = 0U;
    s_sv_server_sched_count = 0U;
    (void)memset(&s_sv_server_sched_tbl, 0, sizeof(s_sv_server_sched_tbl));

    s_sv_server_ctx.initialized = SV_FALSE;
    SV_LOG_INFO("[SERVER] deinit OK");
    return SV_OK;
}
