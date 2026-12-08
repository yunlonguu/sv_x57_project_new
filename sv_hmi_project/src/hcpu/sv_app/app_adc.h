/**
 * @file app_adc.h
 * @brief ADC采样应用层接口定义
 * @date 2026-07-01
 *
 * @note 调用链: App → Server → BSP → HAL
 *       App 层通过 Server 层接口逐个通道配置，然后统一启动
 */

#ifndef APP_ADC_H
#define APP_ADC_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "sv_server_adc.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_APP_ADC extern

/** @brief 应用层ADC通道数量 */
#define APP_ADC_MAX 2

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief 应用层ADC通道枚举
 * @note 直接使用BSP层通道号，1:1映射
 */
typedef enum {
    APP_ADC_CH0 = BSP_ADC_CHANNEL0,    /* ADC通道0 */
    APP_ADC_CH1 = BSP_ADC_CHANNEL1,    /* ADC通道1 */
    APP_ADC_CH2 = BSP_ADC_CHANNEL2,    /* ADC通道2 */
    APP_ADC_CH3 = BSP_ADC_CHANNEL3,    /* ADC通道3 */
} app_adc_channel_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化ADC采样模块
 * @details 逐个通道调用 sv_server_adc_channel_init() 配置，最后调用 sv_server_adc_start() 启动。
 *          ADC轮询线程由 Server 层 sv_server_adc_init() 内部创建并自运行，
 *          无需 App 层再创建线程。
 */
EXTERN_APP_ADC void app_adc_init(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_ADC_H */
