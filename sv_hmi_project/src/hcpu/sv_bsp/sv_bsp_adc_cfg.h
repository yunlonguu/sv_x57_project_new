/**
 * @file sv_bsp_adc_cfg.h
 * @brief ADC板级配置定义，包含通道映射表和配置获取接口
 * @date 2026-03-20
 */

#ifndef SV_BSP_ADC_CFG_H
#define SV_BSP_ADC_CFG_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "bsp_common_adc.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_ADC_CFG extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: BSP 层类型 (sv_bsp_adc_channel_t / sv_bsp_adc_channel_map_t)
 *     已上移至 bsp_common_adc.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 根据BSP层通道ID获取ADC通道映射信息
 * @param channel BSP层通道ID
 * @return 映射信息指针，NULL表示未找到
 * @note 此函数供BSP层内部使用
 */
EXTERN_SV_BSP_ADC_CFG const sv_bsp_adc_channel_map_t* sv_bsp_adc_cfg_get_channel_map(sv_uint8_t channel);



#ifdef __cplusplus
}
#endif

#endif /* SV_BSP_ADC_CFG_H */
