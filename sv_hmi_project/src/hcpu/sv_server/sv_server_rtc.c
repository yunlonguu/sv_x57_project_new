/**
 * @file sv_server_rtc.c
 * @brief RTC服务层实现 (查询-响应模型, 无队列无轮询线程)
 * @date 2026-09-02
 * @note RTC 为单次寄存器读, 瞬时完成, 采用按需查询模型:
 *       App 调用 sv_server_rtc_read_data() 即直接读取硬件当前值
 * @note 不设队列/轮询线程的原因: 队列只会提供过期数据(如4秒未取则读到4秒前的值),
 *       反而比直接读取更不准确; 需要周期性刷新显示时由 App 层定时器驱动本接口
 * @note 内置/外置由 BSP 层配置表决定, 服务层只调 sv_bsp_rtc_* 不感知具体通路
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_log.h"
#include "sv_server_rtc.h"
#include "common_typedefs.h"
#include "sever_common_rtc.h"
#include "sv_bsp_rtc.h"

#include <stddef.h>

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief RTC 服务层资源结构体 (集中管理模块状态)
 */
typedef struct {
    sv_server_rtc_default_cfg_t cfg;             /* 当前生效配置            */
    sv_bool_t                   initialized;     /* 初始化标记              */
    sv_bool_t                   running;         /* 走时标记 (start/stop)   */
} s_rtc_var_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief RTC 服务层资源实例 */
static s_rtc_var_t s_rtc_var = {
    .cfg = {
        .source      = SV_RTC_SOURCE_INTERNAL
    },
    .initialized = SV_FALSE,
    .running     = SV_FALSE
};

/* ======================================================================
 * 全局函数声明 (Global Function Declarations)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 初始化RTC服务层
 * @note 板级参数(I2C通道/芯片型号/管脚等)始终取自 BSP 默认配置表,
 *       服务层只用业务参数(小时制/内置外置来源)覆盖
 */
sv_rtc_err_t sv_server_rtc_init(const sv_server_rtc_default_cfg_t *cfg)
{
    const sv_bsp_rtc_default_cfg_t *def_cfg;
    sv_bsp_rtc_default_cfg_t        bsp_cfg;
    sv_rtc_err_t                    err;

    /* 已初始化则直接返回成功 (幂等) */
    if (s_rtc_var.initialized == SV_TRUE) {
        return SV_RTC_OK;
    }

    /* 板级参数来源: BSP 默认配置表 */
    def_cfg = sv_bsp_rtc_get_default_cfg();
    if (def_cfg == SV_NULL) {
        SV_LOG_INFO("[ERROR] [RTC] sv_server_rtc_init: bsp default cfg is NULL");
        return SV_RTC_ERROR;
    }

    /* 以 BSP 默认配置表为基础, 用服务层业务配置覆盖 */
    bsp_cfg = *def_cfg;
    if (cfg != SV_NULL) {
        bsp_cfg.source      = cfg->source;
    }

    /* BSP 层初始化 (内部按 source 路由到内置 HAL 或外置库) */
    err = sv_bsp_rtc_init(&bsp_cfg);
    if (err != SV_RTC_OK) {
        SV_LOG_INFO("[ERROR] [RTC] sv_server_rtc_init: bsp init failed (%d)", err);
        return err;
    }

    /* 记录实际生效的配置, 供 get_default_cfg 查询 */
    s_rtc_var.cfg.source      = bsp_cfg.source;

    s_rtc_var.initialized = SV_TRUE;
    s_rtc_var.running     = SV_TRUE;          /* 初始化成功后自动开始走时 */

    SV_LOG_INFO("[INFO] [RTC] sv_server_rtc_init: RTC service initialized (source: %d)",
                bsp_cfg.source);

    return SV_RTC_OK;
}

/**
 * @brief 反初始化RTC服务层
 */
sv_rtc_err_t sv_server_rtc_deinit(void)
{
    sv_rtc_err_t err;

    /* 未初始化则直接返回成功 (幂等) */
    if (s_rtc_var.initialized != SV_TRUE) {
        return SV_RTC_OK;
    }

    err = sv_bsp_rtc_deinit();
    if (err != SV_RTC_OK) {
        SV_LOG_INFO("[WARN] [RTC] sv_server_rtc_deinit: bsp deinit failed (%d)", err);
    }

    s_rtc_var.initialized = SV_FALSE;
    s_rtc_var.running     = SV_FALSE;

    return SV_RTC_OK;
}

/**
 * @brief 启动RTC走时
 */
sv_rtc_err_t sv_server_rtc_start(void)
{
    sv_rtc_err_t err;

    if (s_rtc_var.initialized != SV_TRUE) {
        SV_LOG_INFO("[RTC] sv_server_rtc_start: not initialized");
        return SV_RTC_ERROR_NOT_INIT;
    }

    err = sv_bsp_rtc_start();
    if (err != SV_RTC_OK) {
        SV_LOG_INFO("[RTC] sv_server_rtc_start: bsp start failed (%d)", err);
        return err;
    }

    s_rtc_var.running = SV_TRUE;

    return SV_RTC_OK;
}

/**
 * @brief 停止RTC走时
 */
sv_rtc_err_t sv_server_rtc_stop(void)
{
    sv_rtc_err_t err;

    if (s_rtc_var.initialized != SV_TRUE) {
        SV_LOG_INFO("[RTC] sv_server_rtc_stop: not initialized");
        return SV_RTC_ERROR_NOT_INIT;
    }

    err = sv_bsp_rtc_stop();
    if (err != SV_RTC_OK) {
        SV_LOG_INFO("[RTC] sv_server_rtc_stop: bsp stop failed (%d)", err);
        return err;
    }

    s_rtc_var.running = SV_FALSE;

    return SV_RTC_OK;
}

/**
 * @brief 读取当前RTC数据
 */
sv_rtc_err_t sv_server_rtc_read_data(sv_rtc_datetime_t *datetime)
{
    if (datetime == SV_NULL) {
        SV_LOG_INFO("[RTC] sv_server_rtc_read_data: datetime is NULL");
        return SV_RTC_ERROR_PARAM;
    }

    if (s_rtc_var.initialized != SV_TRUE) {
        SV_LOG_INFO("[RTC] sv_server_rtc_read_data: not initialized");
        return SV_RTC_ERROR_NOT_INIT;
    }

    /* 直接读取硬件当前值, 不经过任何缓存/队列 */
    return sv_bsp_rtc_read_data(datetime);
}

/**
 * @brief 写入当前RTC数据
 */
sv_rtc_err_t sv_server_rtc_write_data(const sv_rtc_datetime_t *datetime)
{
    if (datetime == SV_NULL) {
        SV_LOG_INFO("[RTC] sv_server_rtc_write_data: datetime is NULL");
        return SV_RTC_ERROR_PARAM;
    }

    if (s_rtc_var.initialized != SV_TRUE) {
        SV_LOG_INFO("[RTC] sv_server_rtc_write_data: not initialized");
        return SV_RTC_ERROR_NOT_INIT;
    }

    return sv_bsp_rtc_write_data(datetime);
}

/**
 * @brief 获取RTC服务默认配置
 * @warning 返回指向模块内部 static 变量的指针, 多调用者并发访问时
 *          后一次调用会覆盖前一次数据; 单线程环境可安全使用
 */
const sv_server_rtc_default_cfg_t *sv_server_rtc_get_default_cfg(void)
{
    return &s_rtc_var.cfg;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */
/* 无 */
