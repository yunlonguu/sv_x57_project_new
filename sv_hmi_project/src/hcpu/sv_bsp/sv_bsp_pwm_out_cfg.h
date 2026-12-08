/**
 * @file sv_bsp_pwm_out_cfg.h
 * @brief PWM输出板级配置定义，包含通道配置和预设配置接口
 * @date 2026-03-20
 */

#ifndef SV_BSP_PWM_OUT_CFG_H
#define SV_BSP_PWM_OUT_CFG_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_pwm.h"
#include "bsp_common_pwm.h"
#include "common_gpio.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_PWM_OUT_CFG             extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: BSP 层类型 (sv_bsp_pwm_out_channel_t / sv_bsp_pwm_out_channel_map_t /
 *     sv_bsp_pwm_out_info_t) 已上移至 bsp_common_pwm.h, 本文件不再重复定义。 */
/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 根据BSP层通道ID获取PWM通道映射信息
 * @param channel BSP层通道ID
 * @return 映射信息指针，NULL表示未找到
 * @note 此函数供BSP层内部使用
 */
EXTERN_SV_BSP_PWM_OUT_CFG const sv_bsp_pwm_out_channel_map_t* sv_bsp_pwm_out_cfg_get_channel_map(sv_uint8_t channel);

#ifdef __cplusplus
}
#endif

#endif /* SV_BSP_PWM_OUT_CFG_H */
