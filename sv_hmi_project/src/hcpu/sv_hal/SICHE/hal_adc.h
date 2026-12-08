/**
 * @file hal_adc.h
 * @brief ADC硬件抽象层接口定义
 * @date 2026-03-20
 */

#ifndef HAL_ADC_H
#define HAL_ADC_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "hal_common_adc.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_HAL_ADC extern

/** @brief HAL层ADC最大通道数 (GROUP0: 8ch + GROUP2: 8ch) */
#define SV_HAL_ADC_CHANNEL_MAX    8

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: HAL 层结构体 (sv_hal_adc_config_t) 已上移至 hal_common_adc.h,
 *     本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化ADC模块
 * @retval SV_ADC_OK 成功
 * @details 复位模块内部资源表状态, 应在通道初始化前调用一次;
 *          ADC 时钟由 RT-Thread ADC 驱动内部管理
 */
EXTERN_SV_HAL_ADC sv_adc_err_t hal_adc_init(void);

/**
 * @brief 配置并使能单个ADC通道
 * @param[in] cfg ADC单通道配置参数指针
 * @retval SV_ADC_OK 成功
 * @retval SV_ADC_ERROR_PARAM 参数错误
 * @details 按配置的分辨率、转换模式、采样时间等参数使能指定物理通道
 */
EXTERN_SV_HAL_ADC sv_adc_err_t hal_adc_channel_init(const sv_hal_adc_config_t *cfg);

/**
 * @brief 反初始化ADC模块
 * @param[in] physical_ch 统一物理通道号 (0~15)
 * @retval SV_ADC_OK 成功
 * @details 关闭ADC模块，释放资源
 */
EXTERN_SV_HAL_ADC sv_adc_err_t hal_adc_deinit(sv_uint8_t physical_ch);

/**
 * @brief 启动ADC指定通道采样
 * @param[in] physical_ch 统一物理通道号 (0~15)
 * @retval SV_ADC_OK 成功
 */
EXTERN_SV_HAL_ADC sv_adc_err_t hal_adc_start(sv_uint8_t physical_ch);

/**
 * @brief 停止ADC指定通道采样
 * @param[in] physical_ch 统一物理通道号 (0~15)
 * @retval SV_ADC_OK 成功
 */
EXTERN_SV_HAL_ADC sv_adc_err_t hal_adc_stop(sv_uint8_t physical_ch);

/**
 * @brief 获取ADC转换值
 * @param[in] physical_ch 统一物理通道号 (0~15), O(1)资源表索引
 * @param[out] value ADC转换值指针
 * @retval SV_ADC_OK 成功
 * @details 通过统一物理通道号直接 O(1) 定位设备资源后读取
 */
EXTERN_SV_HAL_ADC sv_adc_err_t hal_adc_get_value(sv_uint8_t physical_ch, sv_uint32_t *value);

#ifdef __cplusplus
}
#endif

#endif /* HAL_ADC_H */
