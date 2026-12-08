/**
 * @file hal_common_pwm.h
 * @brief PWM HAL层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 */

#ifndef HAL_COMMON_PWM_H
#define HAL_COMMON_PWM_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_pwm.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_HAL_COMMON_PWM extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief HAL层PWM配置结构体
 * @note 包含PWM初始化所需的所有信息，由BSP层传入
 *       GPIO配置由BSP层负责，HAL层只处理PWM定时器配置
 */
typedef struct {
    sv_uint8_t               logical_channel; /* 逻辑通道号 (BSP映射用, 放第一个) */
    sv_uint8_t               physical_ch;     /* 统一物理通道号 (0~27), O(1)资源表索引 */
    sv_uint32_t              frequency_hz;    /* PWM频率(Hz) */
    sv_uint16_t              duty_cycle;      /* 占空比(0-100, 表示0%-100%) */
    sv_pwm_polarity_t        polarity;        /* 输出极性 */
    sv_uint8_t               gpio_pin;        /* 输出引脚号 (用于判断定时器所属CPU域: PB引脚≥96为LCPU) */
} sv_hal_pwm_config_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* HAL_COMMON_PWM_H */
