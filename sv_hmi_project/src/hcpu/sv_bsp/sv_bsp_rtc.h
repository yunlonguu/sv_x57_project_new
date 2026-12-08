/**
 * @file sv_bsp_rtc.h
 * @brief BSP层 RTC 接口声明 (内置外置配置表 + 透明路由到上层)
 * @date 2026-09-02
 * @note 切换内置/外置只需修改 sv_bsp_rtc.c 中 s_rtc_def_cfg 的 source 字段
 * @note 路由规则:
 *       - source == SV_RTC_SOURCE_INTERNAL → hal_rtc_*        (内置, 走 HAL)
 *       - source == SV_RTC_SOURCE_EXTERNAL → sv_lib_rtc_ext_* (外置, 走第三方库)
 *         第三方库内部再注册 hal_i2c_* / hal_spi_* 函数指针
 */

#ifndef SV_BSP_RTC_H
#define SV_BSP_RTC_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_rtc.h"
#include "bsp_common_rtc.h"
#include "common_i2c.h"
#include "common_spi.h"
#include "sv_bsp_rtc_cfg.h"
#include "hal_rtc.h"
#include "hal_i2c.h"
#include "hal_spi.h"
#include "sv_lib_rtc_ext.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */

#define EXTERN_SV_BSP_RTC extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: BSP 层类型 (sv_bsp_rtc_default_cfg_t / sv_bsp_rtc_pin_item_t /
 *     sv_bsp_rtc_pin_map_t) 已上移至 bsp_common_rtc.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 获取 RTC 默认配置表
 * @return 默认配置指针
 * @warning 返回指向模块内部 static 变量的指针, 多调用者并发访问时
 *          后一次调用会覆盖前一次数据; 单线程环境可安全使用
 */
EXTERN_SV_BSP_RTC const sv_bsp_rtc_default_cfg_t *sv_bsp_rtc_get_default_cfg(void);

/**
 * @brief BSP层RTC初始化 (按配置表项的 source 字段路由)
 * @param[in] cfg RTC配置指针, 为 SV_NULL 时使用内部默认配置表
 *                (可通过 sv_bsp_rtc_get_default_cfg() 获取后修改再传入)
 * @return SV_RTC_OK:成功, 其他:失败
 * @note 路由规则:
 *       - source == SV_RTC_SOURCE_INTERNAL → hal_rtc_init(&cfg->rtc_cfg)
 *       - source == SV_RTC_SOURCE_EXTERNAL → sv_lib_rtc_ext_init(ext_cfg)
 *         (外置库内部再注册 hal_i2c_* / hal_spi_* 函数指针)
 * @note 入参配置会被拷贝到模块内部保存, 调用方无需保持 cfg 生命周期
 * @note 任一失败则清理本模块内部已初始化的资源
 */
EXTERN_SV_BSP_RTC sv_rtc_err_t sv_bsp_rtc_init(const sv_bsp_rtc_default_cfg_t *cfg);

/**
 * @brief BSP层RTC反初始化
 * @return SV_RTC_OK:成功, 其他:失败
 */
EXTERN_SV_BSP_RTC sv_rtc_err_t sv_bsp_rtc_deinit(void);

/**
 * @brief 启动RTC计数 (内部自动路由到内置HAL或外置库)
 * @return SV_RTC_OK:成功, 其他:失败
 * @note 停止状态下时间不再前进, 但时间值保留, 读写时间仍可用
 * @note 典型用法: 校时时先 stop → set_datetime → start, 避免写入过程中秒进位
 */
EXTERN_SV_BSP_RTC sv_rtc_err_t sv_bsp_rtc_start(void);

/**
 * @brief 停止RTC计数 (内部自动路由到内置HAL或外置库)
 * @return SV_RTC_OK:成功, 其他:失败
 * @note 停止后时间值保留且不前进, 读取仍返回停止时刻的时间
 */
EXTERN_SV_BSP_RTC sv_rtc_err_t sv_bsp_rtc_stop(void);

/**
 * @brief 读取RTC数据 (内部自动路由到内置HAL或外置库)
 * @param[out] datetime 日期时间结构体指针 (扁平结构, 含时分秒 + 年月日星期)
 * @return SV_RTC_OK:成功, 其他:失败
 */
EXTERN_SV_BSP_RTC sv_rtc_err_t sv_bsp_rtc_read_data(sv_rtc_datetime_t *datetime);

/**
 * @brief 写入RTC数据 (内部自动路由到内置HAL或外置库)
 * @param[in] datetime 日期时间结构体指针 (扁平结构, 含时分秒 + 年月日星期)
 * @return SV_RTC_OK:成功, 其他:失败
 */
EXTERN_SV_BSP_RTC sv_rtc_err_t sv_bsp_rtc_write_data(const sv_rtc_datetime_t *datetime);

#ifdef __cplusplus
}
#endif

#endif /* SV_BSP_RTC_H */
