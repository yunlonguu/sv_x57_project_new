/**
 * @file sv_bsp_pulse_in_cfg.h
 * @brief 脉冲输入板级配置定义，包含通道配置和预设配置接口
 * @date 2026-03-20
 */

#ifndef SV_BSP_PULSE_IN_CFG_H
#define SV_BSP_PULSE_IN_CFG_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_gpio.h"
#include "bsp_common_pulse_in.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_PULSE_IN_CFG extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: BSP 层类型 (sv_bsp_pulse_in_channel_t / sv_bsp_pulse_in_map_t)
 *     已上移至 bsp_common_pulse_in.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 获取脉冲输入预设配置表
 * @param[out] config 配置表指针
 * @param[in] count 请求的通道数量
 * @return 实际复制的通道数量
 * @retval SV_PULSE_IN_ERROR_PARAM 参数错误
 */
EXTERN_SV_BSP_PULSE_IN_CFG int bsp_pulse_in_cfg_get_table(sv_bsp_pulse_in_map_t *config, sv_uint32_t count);

#ifdef __cplusplus
}
#endif

#endif /* SV_BSP_PULSE_IN_CFG_H */
