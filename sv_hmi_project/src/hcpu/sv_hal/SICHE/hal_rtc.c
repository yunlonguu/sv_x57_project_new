/**
 * @file hal_rtc.c
 * @brief RTC硬件抽象层实现 (SF32LB58X 内置RTC)
 * @date 2026-09-02
 * @note 本文件当前仅提供HAL层接口骨架, 各函数内部逻辑待实现 (TODO)
 * @note 实现要点参考:
 *       - 同目录 hal_i2c.c / hal_spi.c (资源表与初始化流程写法)
 *       - SDK 头文件: drivers/Include/bf0_hal_rtc.h (HAL_RTC_* 系列接口)
 * @note 前置条件: 板级需开启 BSP_USING_RTC
 *       (当前 project/hcpu/build_sv_board_58x_hcpu/rtconfig.h 未定义该宏)
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_log.h"
#include "hal_rtc.h"
#include "common_typedefs.h"
#include "common_rtc.h"

#include <stddef.h>

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** @brief 默认小时制 (24小时制) */
#define SV_HAL_RTC_DEFAULT_HOUR_FORMAT      SV_RTC_HOUR_FORMAT_24

/** @brief 默认分频A整数部分 (SDK 参考值) */
#define SV_HAL_RTC_DEFAULT_DIV_A_INT        0x00U

/** @brief 默认分频A小数部分 (SDK 参考值) */
#define SV_HAL_RTC_DEFAULT_DIV_A_FRAC       0x00U

/** @brief 默认分频B (SDK 参考值) */
#define SV_HAL_RTC_DEFAULT_DIV_B            0x00U

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief RTC 分频/校准参数 (HAL 内部使用, 不对外暴露)
 * @note 用于把 32.768kHz 时钟源分频到 1Hz, 并补偿晶振 ppm 偏差
 * @note 取值需按实际晶振实测标定, 标定结果只改本层, 不影响上层接口
 */
typedef struct {
    sv_uint32_t             div_a_int;       /* 分频A整数部分 (0x00~0x80)*/
    sv_uint32_t             div_a_frac;      /* 分频A小数部分            */
    sv_uint32_t             div_b;           /* 分频B (0x00~0x100)       */
} sv_hal_rtc_div_cfg_t;

/**
 * @brief RTC 设备资源结构体 (集中管理模块状态)
 */
typedef struct {
    sv_hal_rtc_config_t     config;          /* 当前生效的配置           */
    sv_bool_t               initialized;     /* 初始化标记               */
    sv_bool_t               running;         /* 走时标记 (start/stop)    */
} sv_hal_rtc_resource_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/**
 * @brief RTC 分频/校准参数实例 (HAL 内部生效值, 不对外暴露)
 */
static const sv_hal_rtc_div_cfg_t s_rtc_div_cfg = {
    .div_a_int  = SV_HAL_RTC_DEFAULT_DIV_A_INT,
    .div_a_frac = SV_HAL_RTC_DEFAULT_DIV_A_FRAC,
    .div_b      = SV_HAL_RTC_DEFAULT_DIV_B
};

/** @brief RTC 设备资源实例 */
static sv_hal_rtc_resource_t s_rtc_resource = {
    .config = {
        .hour_format = SV_HAL_RTC_DEFAULT_HOUR_FORMAT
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

/**
 * @brief 校验日期时间参数合法性
 * @param[in] datetime 日期时间结构体指针
 * @return SV_RTC_OK:合法, SV_RTC_ERROR_TIME_INVALID:非法
 */
static sv_rtc_err_t sv_hal_rtc_check_datetime(const sv_rtc_datetime_t *datetime);

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 初始化内置RTC
 * @note 流程: 参数校验 → 保存对外配置 → 使能时钟 → 初始化外设 → 标记初始化完成
 */
sv_rtc_err_t hal_rtc_init(const sv_hal_rtc_config_t *cfg)
{
    /* 参数校验 */
    if (cfg == SV_NULL) {
        SV_LOG_INFO("[HAL RTC] hal_rtc_init: cfg is NULL");
        return SV_RTC_ERROR_PARAM;
    }

    /* 已初始化则直接返回成功 (幂等) */
    if (s_rtc_resource.initialized == SV_TRUE) {
        return SV_RTC_OK;
    }

    /* 保存对外配置 (分频/校准参数取 HAL 内部 s_rtc_div_cfg, 不来自上层) */
    s_rtc_resource.config.hour_format = cfg->hour_format;

    /* TODO: 使能 RTC 模块时钟 (HAL_RCC_EnableModule)
     * TODO: 初始化 RTC 外设 (HAL_RTC_Init, 传入 hour_format 与 s_rtc_div_cfg 的分频参数)
     *       参考 SDK: drivers/Include/bf0_hal_rtc.h
     * TODO: 初始化成功后自动启动走时, 并置 running = SV_TRUE
     * TODO: 失败时返回对应错误码
     */
    SV_LOG_INFO("[HAL RTC] hal_rtc_init: TODO not implemented (format: %d, div_a: %d.%d, div_b: %d)",
                s_rtc_resource.config.hour_format,
                s_rtc_div_cfg.div_a_int,
                s_rtc_div_cfg.div_a_frac,
                s_rtc_div_cfg.div_b);

    return SV_RTC_ERROR_NOT_IMPL;
}

/**
 * @brief 反初始化内置RTC
 */
sv_rtc_err_t hal_rtc_deinit(void)
{
    /* 未初始化则直接返回成功 (幂等) */
    if (s_rtc_resource.initialized != SV_TRUE) {
        return SV_RTC_OK;
    }

    /* TODO: 反初始化 RTC 外设 (HAL_RTC_DeInit)
     * TODO: 关闭 RTC 模块时钟, 并置 initialized = SV_FALSE, running = SV_FALSE
     */
    SV_LOG_INFO("[HAL RTC] hal_rtc_deinit: TODO not implemented");

    return SV_RTC_ERROR_NOT_IMPL;
}

/**
 * @brief 启动内置RTC计数 (恢复走时)
 */
sv_rtc_err_t hal_rtc_start(void)
{
    if (s_rtc_resource.initialized != SV_TRUE) {
        SV_LOG_INFO("[HAL RTC] hal_rtc_start: not initialized");
        return SV_RTC_ERROR_NOT_INIT;
    }

    /* 已在走时则直接返回成功 (幂等) */
    if (s_rtc_resource.running == SV_TRUE) {
        return SV_RTC_OK;
    }

    /* TODO: 启动 RTC 计数 (清除停止位 / 恢复分频计数), 置 running = SV_TRUE
     *       参考 SDK 的 RTC 控制寄存器 (如 CR 的 START/STOP 位)
     */
    SV_LOG_INFO("[HAL RTC] hal_rtc_start: TODO not implemented");

    return SV_RTC_ERROR_NOT_IMPL;
}

/**
 * @brief 停止内置RTC计数 (暂停走时)
 */
sv_rtc_err_t hal_rtc_stop(void)
{
    if (s_rtc_resource.initialized != SV_TRUE) {
        SV_LOG_INFO("[HAL RTC] hal_rtc_stop: not initialized");
        return SV_RTC_ERROR_NOT_INIT;
    }

    /* 已停止则直接返回成功 (幂等) */
    if (s_rtc_resource.running != SV_TRUE) {
        return SV_RTC_OK;
    }

    /* TODO: 停止 RTC 计数 (置停止位), 置 running = SV_FALSE
     * @note 停止后时间值保留, 读取仍返回停止时刻的时间
     */
    SV_LOG_INFO("[HAL RTC] hal_rtc_stop: TODO not implemented");

    return SV_RTC_ERROR_NOT_IMPL;
}

/**
 * @brief 读取RTC数据
 */
sv_rtc_err_t hal_rtc_read_data(sv_rtc_datetime_t *datetime)
{
    if (datetime == SV_NULL) {
        SV_LOG_INFO("[HAL RTC] hal_rtc_read_data: datetime is NULL");
        return SV_RTC_ERROR_PARAM;
    }

    if (s_rtc_resource.initialized != SV_TRUE) {
        SV_LOG_INFO("[HAL RTC] hal_rtc_read_data: not initialized");
        return SV_RTC_ERROR_NOT_INIT;
    }

    /* TODO: 调用 HAL_RTC_GetTime + HAL_RTC_GetDate 一次性读取后拆分填充
     * @note 必须处理跨秒风险: 建议连续读取直到两次秒值一致,
     *       或先读 time 再读 date, 若秒数为 59 或 0 则重读一次
     * TODO: SDK 年份为 1900 偏移, 需做 (year + 1900) 换算
     */
    SV_LOG_INFO("[HAL RTC] hal_rtc_read_data: TODO not implemented");

    return SV_RTC_ERROR_NOT_IMPL;
}

/**
 * @brief 写入RTC数据
 */
sv_rtc_err_t hal_rtc_write_data(const sv_rtc_datetime_t *datetime)
{
    sv_rtc_err_t err;

    if (datetime == SV_NULL) {
        SV_LOG_INFO("[HAL RTC] hal_rtc_write_data: datetime is NULL");
        return SV_RTC_ERROR_PARAM;
    }

    if (s_rtc_resource.initialized != SV_TRUE) {
        SV_LOG_INFO("[HAL RTC] hal_rtc_write_data: not initialized");
        return SV_RTC_ERROR_NOT_INIT;
    }

    err = sv_hal_rtc_check_datetime(datetime);
    if (err != SV_RTC_OK) {
        SV_LOG_INFO("[HAL RTC] hal_rtc_write_data: invalid (y: %d m: %d d: %d h: %d)",
                    datetime->year, datetime->month, datetime->day, datetime->hours);
        return err;
    }

    /* TODO: 调用 HAL_RTC_SetTime + HAL_RTC_SetDate 写入
     * @note 建议先写 date 再写 time, 一次性完成以保证跨秒/跨天一致性
     * TODO: SDK 年份为 1900 偏移, 需做 (year - 1900) 换算
     * @note 小时制固定 24h(本层默认, 业务层不再下发), 无需处理 12h / AM-PM 编码
     */
    SV_LOG_INFO("[HAL RTC] hal_rtc_write_data: TODO not implemented");

    return SV_RTC_ERROR_NOT_IMPL;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */

/**
 * @brief 校验日期时间参数合法性
 */
static sv_rtc_err_t sv_hal_rtc_check_datetime(const sv_rtc_datetime_t *datetime)
{
    sv_uint8_t hour_max;

    if (datetime == SV_NULL) {
        return SV_RTC_ERROR_TIME_INVALID;
    }

    /* 小时上限随小时制变化: 12小时制最大12, 24小时制最大23 */
    hour_max = (s_rtc_resource.config.hour_format == SV_RTC_HOUR_FORMAT_12)
               ? 12U : 23U;

    if ((datetime->hours > hour_max) ||
        (datetime->minutes > 59U) ||
        (datetime->seconds > 59U)) {
        return SV_RTC_ERROR_TIME_INVALID;
    }

    if ((datetime->year < SV_RTC_YEAR_MIN) || (datetime->year > SV_RTC_YEAR_MAX)) {
        return SV_RTC_ERROR_TIME_INVALID;
    }

    if ((datetime->month < 1U) || (datetime->month > 12U)) {
        return SV_RTC_ERROR_TIME_INVALID;
    }

    if ((datetime->day < 1U) || (datetime->day > 31U)) {
        return SV_RTC_ERROR_TIME_INVALID;
    }

    return SV_RTC_OK;
}
