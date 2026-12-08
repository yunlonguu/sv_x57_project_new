/**
 * @file sv_server_sleep.c
 * @brief 休眠/唤醒服务层实现
 * @date 2026-08-11
 *
 * @note 架构:
 *       App 层传入两个回调 → Server 层管理线程循环判断
 *       - condition_fn: 休眠条件判断 (App 层实现)
 *       - action_fn:    执行休眠动作 (App 层实现)
 *
 *       Server 层线程:
 *         while(1) {
 *             sv_os_delay_ms(interval);
 *             if (condition_fn()) {
 *                 action_fn();
 *             }
 *         }
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_server_sleep.h"
#include "common_log.h"
#include "sv_os.h"
#include "sv_bsp_sleep.h"
#include <string.h>

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief 休眠服务层内部状态 */
typedef struct {
    sv_bool_t                initialized;     /* 是否已初始化             */
    sv_thread_t              thread;          /* 休眠管理线程句柄         */
} s_sleep_var_t;

static s_sleep_var_t s_sleep_var;

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

static void sv_server_sleep_task(void *argument);

/* ======================================================================
 * 公共函数实现 (Public Functions)
 * ====================================================================== */

/**
 * @brief 获取休眠板载默认配置
 * @param channel 休眠唤醒逻辑通道号
 * @return 默认配置指针，NULL表示通道号无效
 * @note 从 BSP 层读取默认值并赋值到 Server 层结构体, 类型完全解耦
 */
const sv_server_sleep_default_cfg_t *sv_server_sleep_get_default_cfg(sv_uint8_t channel)
{
    static sv_server_sleep_default_cfg_t s_cfg;
    const sv_bsp_sleep_default_cfg_t *bsp_cfg = sv_bsp_sleep_get_default_cfg(channel);

    if (bsp_cfg == SV_NULL) {
        return SV_NULL;
    }

    s_cfg.channel     = channel;
    s_cfg.mode        = bsp_cfg->mode;
    s_cfg.wakeup_src  = bsp_cfg->wakeup_src;
    s_cfg.wakeup_mode = bsp_cfg->wakeup_mode;

    return &s_cfg;
}

/**
 * @brief 初始化指定休眠唤醒通道
 * @param cfg 休眠配置参数 (输入, 含 channel 字段)
 * @return SV_SLEEP_OK:成功，其他:失败
 * @note TODO: 校验并下传配置到 BSP 层
 */
sv_sleep_err_t sv_server_sleep_channel_init(const sv_server_sleep_default_cfg_t *cfg)
{
    sv_bsp_sleep_default_cfg_t bsp_cfg;
    sv_sleep_err_t ret;

    if (cfg == SV_NULL) {
        return SV_SLEEP_ERROR_PARAM;
    }
    if (cfg->mode >= SV_SLEEP_MODE_MAX) {
        return SV_SLEEP_ERROR_PARAM;
    }
    if (cfg->wakeup_src >= SV_SLEEP_WAKEUP_SRC_MAX) {
        return SV_SLEEP_ERROR_PARAM;
    }

    /* 构造 BSP 配置并调用 sv_bsp_sleep_init 下传 */
    bsp_cfg.channel     = cfg->channel;
    bsp_cfg.mode        = cfg->mode;
    bsp_cfg.wakeup_src  = cfg->wakeup_src;
    bsp_cfg.wakeup_mode = cfg->wakeup_mode;

    ret = sv_bsp_sleep_init(&bsp_cfg);
    if (ret != SV_SLEEP_OK) {
        SV_LOG_INFO("[SLEEP] channel_init ch=%u fail: %d",
                    (unsigned int)cfg->channel, (int)ret);
        return ret;
    }

    SV_LOG_INFO("[SLEEP] channel_init ch=%u mode=%d wakeup_src=%d",
                (unsigned int)cfg->channel, (int)cfg->mode, (int)cfg->wakeup_src);
    return SV_SLEEP_OK;
}

/**
 * @brief 初始化休眠服务层
 */
sv_sleep_err_t sv_server_sleep_init(void)
{
    sv_thread_cfg_t t_cfg;

    if (s_sleep_var.initialized == SV_TRUE) {
        return SV_SLEEP_OK;
    }

    /* 创建休眠管理线程 */
    (void)memset(&t_cfg, 0, sizeof(t_cfg));
    t_cfg.name       = "SleepSvr";
    t_cfg.stack_size = SV_SERVER_SLEEP_TASK_STACK_SIZE;
    t_cfg.priority   = SV_SERVER_SLEEP_TASK_PRIORITY;
    t_cfg.entry      = sv_server_sleep_task;
    t_cfg.arg        = SV_NULL;
    s_sleep_var.thread     = sv_thread_create(&t_cfg);
    if (s_sleep_var.thread.handle == SV_NULL) {
        SV_LOG_INFO("[SLEEP] thread create failed");
        return SV_SLEEP_ERROR_PARAM;
    }
    (void)sv_thread_startup(s_sleep_var.thread);

    s_sleep_var.initialized = SV_TRUE;
    SV_LOG_INFO("[SLEEP] init OK");
    return SV_SLEEP_OK;
}

/**
 * @brief 反初始化休眠服务层
 */
sv_sleep_err_t sv_server_sleep_deinit(void)
{
    sv_sleep_err_t ret;

    if (s_sleep_var.initialized == SV_FALSE) {
        return SV_SLEEP_OK;
    }

    s_sleep_var.initialized = SV_FALSE;

    /* 删除休眠管理线程 */
    if (s_sleep_var.thread.handle != SV_NULL) {
        (void)sv_thread_delete(s_sleep_var.thread);
        s_sleep_var.thread.handle = SV_NULL;
    }

    /* 调用 BSP 层反初始化 */
    ret = sv_bsp_sleep_deinit();
    if (ret != SV_SLEEP_OK) {
        SV_LOG_INFO("[SLEEP] bsp deinit fail: %d", (int)ret);
    }

    SV_LOG_INFO("[SLEEP] deinit OK");
    return SV_SLEEP_OK;
}

/**
 * @brief 开始休眠 (启动休眠管理/使能休眠)
 * @note TODO: 使能休眠管理逻辑, 开始监听休眠条件
 */
sv_sleep_err_t sv_server_sleep_start(void)
{
    sv_sleep_err_t ret;

    if (s_sleep_var.initialized == SV_FALSE) {
        return SV_SLEEP_ERROR_NOT_INIT;
    }

    /* 调用 BSP 层启动休眠 */
    ret = sv_bsp_sleep_start();
    if (ret != SV_SLEEP_OK) {
        SV_LOG_INFO("[SLEEP] bsp start fail: %d", (int)ret);
        return ret;
    }

    SV_LOG_INFO("[SLEEP] start");
    return SV_SLEEP_OK;
}

/**
 * @brief 停止休眠 (停止休眠管理/阻止休眠)
 * @note TODO: 禁用休眠管理逻辑, 阻止系统进入休眠
 */
sv_sleep_err_t sv_server_sleep_stop(void)
{
    sv_sleep_err_t ret;

    if (s_sleep_var.initialized == SV_FALSE) {
        return SV_SLEEP_ERROR_NOT_INIT;
    }

    /* 调用 BSP 层停止休眠 */
    ret = sv_bsp_sleep_stop();
    if (ret != SV_SLEEP_OK) {
        SV_LOG_INFO("[SLEEP] bsp stop fail: %d", (int)ret);
        return ret;
    }

    SV_LOG_INFO("[SLEEP] stop");
    return SV_SLEEP_OK;
}

/**
 * @brief 进入低功耗 (通知各模块并进入休眠)
 * @note TODO: 调用 BSP 层进入休眠流程
 */
sv_sleep_err_t sv_server_sleep_enter(void)
{
    sv_sleep_err_t ret;

    if (s_sleep_var.initialized == SV_FALSE) {
        return SV_SLEEP_ERROR_NOT_INIT;
    }

    /* 调用 BSP 层进入休眠流程 */
    ret = sv_bsp_sleep_enter();
    if (ret != SV_SLEEP_OK) {
        SV_LOG_INFO("[SLEEP] bsp enter fail: %d", (int)ret);
        return ret;
    }

    SV_LOG_INFO("[SLEEP] enter low-power");
    return SV_SLEEP_OK;
}

/**
 * @brief 退出低功耗 (从休眠/关机中唤醒恢复)
 * @note TODO: 调用 BSP 层退出低功耗流程
 */
sv_sleep_err_t sv_server_sleep_exit(void)
{
    sv_sleep_err_t ret;

    if (s_sleep_var.initialized == SV_FALSE) {
        return SV_SLEEP_ERROR_NOT_INIT;
    }

    /* 调用 BSP 层退出低功耗流程 */
    ret = sv_bsp_sleep_exit();
    if (ret != SV_SLEEP_OK) {
        SV_LOG_INFO("[SLEEP] bsp exit fail: %d", (int)ret);
        return ret;
    }

    SV_LOG_INFO("[SLEEP] exit low-power");
    return SV_SLEEP_OK;
}

/* ======================================================================
 * 休眠管理线程 (Private Task)
 * ====================================================================== */

/**
 * @brief 休眠管理线程入口
 * @note  TODO: 根据 start/stop 状态判断休眠时机, 满足条件时调用 enter
 */
static void sv_server_sleep_task(void *argument)
{
    (void)argument;
    SV_LOG_INFO("[SLEEP] task started");

    for (;;) {
        sv_os_delay_ms(SV_SERVER_SLEEP_CHECK_INTERVAL_MS);

        /* TODO: 根据休眠条件判断是否进入休眠 */
    }
}
