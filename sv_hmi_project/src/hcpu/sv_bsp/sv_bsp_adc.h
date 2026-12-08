/**
 * @file sv_bsp_adc.h
 * @brief ADC板级支持包接口定义
 * @date 2026-03-20
 */

#ifndef SV_BSP_ADC_H
#define SV_BSP_ADC_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "sv_bsp_adc_cfg.h"
#include "bsp_common_adc.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_ADC extern

/**
 * @brief ADC组最大通道数
 */
#define BSP_ADC_GROUP_CHANNEL_MAX    32

/**
 * @brief ADC组数
 * @note 根据硬件平台实际支持的ADC组数修改此宏
 *       HPM6800平台支持4个ADC组（GROUP0-GROUP3）
 */
#define BSP_ADC_GROUP_MAX            2

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: BSP 层类型 (sv_bsp_adc_channel_t / sv_bsp_adc_channel_map_t /
 *     sv_bsp_adc_default_cfg_t) 已上移至 bsp_common_adc.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 配置ADC模块
 * @param cfg ADC通道配置指针 (输入，单通道)
 * @return 0:成功，其他:失败
 * @note 每次调用配置一个ADC通道
 */
EXTERN_SV_BSP_ADC sv_adc_err_t sv_bsp_adc_channel_init(const sv_bsp_adc_default_cfg_t *cfg);

/**
 * @brief 获取指定ADC通道的采样值
 * @param channel ADC通道号
 * @param value 指向存储采样值的指针
 * @return 0:成功，其他:失败
 */
EXTERN_SV_BSP_ADC sv_adc_err_t sv_bsp_adc_get_value(sv_uint8_t channel, sv_uint32_t *value);

/**
 * @brief 启动ADC指定通道采样
 * @param channel ADC通道号
 * @return 0:成功，其他:失败
 */
EXTERN_SV_BSP_ADC sv_adc_err_t sv_bsp_adc_start(sv_uint8_t channel);

/**
 * @brief 停止ADC指定通道采样
 * @param channel ADC通道号
 * @return 0:成功，其他:失败
 */
EXTERN_SV_BSP_ADC sv_adc_err_t sv_bsp_adc_stop(sv_uint8_t channel);

/**
 * @brief 反初始化ADC模块
 * @param channel ADC通道号（预留参数，当前未使用）
 * @return 0:成功，其他:失败
 */
EXTERN_SV_BSP_ADC sv_adc_err_t sv_bsp_adc_deinit(sv_uint8_t channel);

/**
 * @brief 获取指定通道的ADC板载默认配置
 * @param channel BSP层通道ID
 * @return 默认配置指针，NULL表示通道号无效
 */
EXTERN_SV_BSP_ADC const sv_bsp_adc_default_cfg_t *sv_bsp_adc_cfg_get_default_cfg(sv_uint8_t channel);

#ifdef __cplusplus
}
#endif

#endif /* SV_BSP_ADC_H */
