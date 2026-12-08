/**
 * @file sv_bsp_sleep_cfg.h
 * @brief 休眠板级配置定义，包含唤醒脚映射表和配置获取接口
 * @date 2026-08-24
 */

#ifndef SV_BSP_SLEEP_CFG_H
#define SV_BSP_SLEEP_CFG_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_gpio.h"
#include "common_sleep.h"
#include "bsp_common_sleep.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_SLEEP_CFG       extern

/* 休眠默认配置默认值 */
/** @brief SLEEP默认配置宏已集中到 sv_bsp_common_cfg.h (SV_SLEEP_CHx_*_CFG) */

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: BSP 层类型 (sv_bsp_sleep_wakeup_ch_t / sv_bsp_sleep_wakeup_map_t)
 *     已上移至 bsp_common_sleep.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 根据BSP层唤醒通道ID获取休眠唤醒映射信息
 * @param ch BSP层唤醒通道ID
 * @return 映射信息指针，NULL表示未找到
 * @note 此函数供BSP层内部使用
 */
EXTERN_SV_BSP_SLEEP_CFG const sv_bsp_sleep_wakeup_map_t* sv_bsp_sleep_cfg_get_wakeup_map(sv_uint8_t ch);

#ifdef __cplusplus
}
#endif

#endif /* SV_BSP_SLEEP_CFG_H */
