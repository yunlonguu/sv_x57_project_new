/**
 * @file bsp_common_adc.h
 * @brief ADC BSP层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 */

#ifndef BSP_COMMON_ADC_H
#define BSP_COMMON_ADC_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_adc.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_COMMON_ADC extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief BSP层ADC通道枚举
 * @note 定义板载所有ADC通道（共8个）
 */
typedef enum {
    BSP_ADC_CHANNEL0 = 0,    /* ADC通道0 */
    BSP_ADC_CHANNEL1,        /* ADC通道1 */
    BSP_ADC_CHANNEL2,        /* ADC通道2 */
    BSP_ADC_CHANNEL3,        /* ADC通道3 */
    BSP_ADC_CHANNEL4,        /* ADC通道4 */
    BSP_ADC_CHANNEL5,        /* ADC通道5 */
    BSP_ADC_CHANNEL6,        /* ADC通道6 */
    BSP_ADC_CHANNEL7,        /* ADC通道7 */
    BSP_ADC_CHANNEL_MAX      /* 通道总数：8 */
} sv_bsp_adc_channel_t;

/**
 * @brief ADC通道完整映射表结构体（全量预定义）
 * @note 包含通道映射和组配置的所有信息
 */
typedef struct {
    sv_uint8_t              logical_ch;      /* 逻辑通道号 */  
    sv_uint32_t             gpio_pin;        /* GPIO引脚 */
    sv_uint8_t              physical_ch;     /* 统一物理通道号 (BAT1:0~7, SDADC:8~15) */
} sv_bsp_adc_channel_map_t;

/**
 * @brief ADC通道默认配置结构体 (统一复用通用配置 sv_adc_cfg_t)
 * @note 内容与 sv_adc_cfg_t 一致, 包装一层以便 BSP 层独立扩展而不影响公共类型
 */
typedef struct {
    sv_adc_cfg_t parm;      /* ADC通用配置参数 */
} sv_bsp_adc_default_cfg_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* BSP_COMMON_ADC_H */
