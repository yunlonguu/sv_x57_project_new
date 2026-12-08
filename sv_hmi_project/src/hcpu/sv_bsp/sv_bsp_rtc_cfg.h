/**
 * @file sv_bsp_rtc_cfg.h
 * @brief BSP层 RTC 板级管脚配置定义 (仅管脚编号声明)
 * @date 2026-09-02
 * @note 引脚编号仅管理原理图级, GPIO复用功能/时钟/控制器配置由 HAL 层内部完成
 * @note 本文件只放管脚相关配置; 设备参数(型号/内置外置/通信配置)见 sv_bsp_rtc.h
 */

#ifndef SV_BSP_RTC_CFG_H
#define SV_BSP_RTC_CFG_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "bsp_common_rtc.h"
#include "common_i2c.h"
#include "common_gpio.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */

#define EXTERN_SV_BSP_RTC_CFG extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: BSP 层类型 (sv_bsp_rtc_pin_item_t / sv_bsp_rtc_pin_map_t)
 *     已上移至 bsp_common_rtc.h, 本文件不再重复定义。 */

/* ======================================================================
 * 查询接口 (Query Functions)
 * ====================================================================== */

/**
 * @brief 获取内置 RTC 引脚映射组
 * @return 内置 RTC 引脚映射组指针 (含 pin_count/pins)
 * @note 内置 RTC 无外部通信引脚, 返回 pin_count = 0 的空映射组
 */
EXTERN_SV_BSP_RTC_CFG const sv_bsp_rtc_pin_map_t *
    sv_bsp_rtc_cfg_get_internal_pin_map(void);

/**
 * @brief 获取外置 RTC 引脚映射组
 * @return 外置 RTC 引脚映射组指针 (含 pin_count/pins)
 * @note 外置 RTC 走 I2C/SPI, 返回对应通信引脚
 */
EXTERN_SV_BSP_RTC_CFG const sv_bsp_rtc_pin_map_t *
    sv_bsp_rtc_cfg_get_external_pin_map(void);

#ifdef __cplusplus
}
#endif

#endif /* SV_BSP_RTC_CFG_H */
