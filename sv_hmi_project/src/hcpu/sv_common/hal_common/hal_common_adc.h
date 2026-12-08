/**
 * @file hal_common_adc.h
 * @brief ADC HAL层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 */

#ifndef HAL_COMMON_ADC_H
#define HAL_COMMON_ADC_H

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
#define EXTERN_SV_HAL_COMMON_ADC extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief HAL层ADC配置结构体（单通道）
 * @note physical_ch 为统一物理通道号 (0~7)，O(1)资源表索引
 *       仅 BAT1(GPADC1): 0~7 可用
 */
typedef struct {
    sv_uint8_t              logical_channel; /* 逻辑通道号 (BSP映射用) */
    sv_uint8_t              physical_ch;     /* 统一物理通道号 (0~7) */
    sv_uint32_t             gpio_pin;        /* GPIO引脚 */
    sv_adc_mode_t           mode;            /* 转换模式 */
    sv_adc_clock_divider_t  clk_div;         /* ADC时钟分频 */
    sv_adc_trigger_t        trigger_source;  /* 触发源 */
    sv_uint16_t             sample_time;     /* 采样时间 */
    sv_uint32_t             sample_cycles;   /* 自定义采样周期 */
    sv_adc_resolution_t     resolution;      /* ADC分辨率 */
} sv_hal_adc_config_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* HAL_COMMON_ADC_H */
