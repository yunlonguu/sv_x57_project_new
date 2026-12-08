/**
 * @file sever_common_adc.h
 * @brief ADC(模拟数字转换器)公共类型定义(跨平台统一)
 * @author 
 * @date 2026-01-14
 */

#ifndef SEVER_COMMON_ADC_H
#define SEVER_COMMON_ADC_H

#include "common_typedefs.h"
#include "common_adc.h"
#include "common_gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */

/* 注: ADC 跨层共享的宏 (SV_ADC_BAT1_PHYSICAL_CH / SV_ADC_SDADC_PHYSICAL_CH /
 *     SV_ADC_PHYSICAL_CH_MAX) 已上移至通用层 common_adc.h, 本层不再重复定义。 */

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: ADC 跨层共享的枚举与结构体 (sv_adc_group_t / sv_adc_resolution_t / sv_adc_mode_t /
 *     sv_adc_clock_divider_t / sv_adc_trigger_t / sv_adc_vref_source_t / sv_adc_input_mode_t /
 *     sv_adc_cfg_t / sv_adc_err_t) 已上移至通用层 common_adc.h, 本层不再重复定义。
 *     以下为 Server 层专属类型, 其中 sv_server_adc_result_t / sv_server_adc_default_cfg_t
 *     由 sv_server_adc.h 下移至此, 供 App/Server/BSP 共用。 */

/**
 * @brief ADC状态(Server层)
 */
typedef enum {
    SV_ADC_STATE_IDLE = 0,           /* 空闲状态 */
    SV_ADC_STATE_CONVERTING,         /* 转换中 */
    SV_ADC_STATE_COMPLETE,           /* 转换完成 */
    SV_ADC_STATE_ERROR               /* 错误状态 */
} sv_server_adc_state_t;

/**
 * @brief ADC值类型(服务层)
 */
typedef enum {
    SV_ADC_VALUE_RAW = 0,      /* 原始值       */
    SV_ADC_VALUE_FILTER        /* 滤波后的值   */
} sv_server_adc_value_type_t;

/**
 * @brief ADC滤波器类型(服务层)
 * @note  各类型对应算法 (由 sv_server_adc_sample_process 实现):
 *        NO1: 简单均值滤波   —— sum / sample_num
 *        NO2: 去极值均值滤波 —— (sum - Max - Min) / (sample_num - 2)
 *        NO3: 滑动平均滤波   —— 滑窗减最旧加最新后取均值
 */
typedef enum {
    SV_ADC_FILTER_NO1 = 0,     /* 简单均值滤波: sum / sample_num               */
    SV_ADC_FILTER_NO2,         /* 去极值均值滤波: (sum - Max - Min)/(num - 2)  */
    SV_ADC_FILTER_NO3,         /* 滑动平均滤波: 滑窗减旧加新后取均值             */
    SV_ADC_FILTER_MAX          /* 滤波器类型最大值 (仅作边界, 不可作为参数传入)  */
} sv_server_adc_filter_type_t;

/**
 * @brief ADC结果结构体
 */
typedef struct {
    sv_uint8_t    channel;     /* ADC通道号 */
    sv_adc_err_t  err;         /* 错误码 */
    sv_uint32_t   value;       /* ADC采样值 */
    sv_bool_t     is_updated;  /* 数据更新标志 */
} sv_server_adc_result_t;

/**
 * @brief Server层ADC默认配置结构体（服务层通道参数 + 通用配置参数）
 * @note 扁平字段为服务层通道级参数 (channel 由App层在调用 sv_server_adc_channel_init 前填入);
 *       parm 携带来自BSP板级默认值的 sv_adc_cfg_t
 */
typedef struct {
    sv_uint8_t                    channel;       /* ADC通道号（App层填入） */
    sv_server_adc_filter_type_t   filter_type;   /* 滤波器类型 */
    sv_uint16_t                   sample_num;    /* 采样次数 */
    sv_uint16_t                   period;        /* 采样周期(ms) */
    sv_bool_t                     auto_report;   /* 自动上报标志 */
    sv_server_adc_value_type_t    value_type;    /* 值类型(原始/滤波) */
    sv_adc_cfg_t                  parm;          /* ADC通用配置参数（来自BSP层） */
} sv_server_adc_default_cfg_t;

/**
 * @brief ADC转换完成回调函数类型(单通道, Server层)
 */
typedef void (*sv_server_adc_callback_t)(void *handle, sv_uint32_t value);

#ifdef __cplusplus
}
#endif

#endif /* SEVER_COMMON_ADC_H */
