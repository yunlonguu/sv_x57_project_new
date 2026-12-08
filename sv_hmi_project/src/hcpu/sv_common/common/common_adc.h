/**
 * @file common_adc.h
 * @brief ADC 通用层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 */

#ifndef COMMON_ADC_H
#define COMMON_ADC_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_COMMON_ADC extern

/* 注: 本层宏统一使用 SV_ 前缀, 避免与 SDK 头文件 (bf0_hal_*.h) 的同名宏冲突。
 *     例如 SDK bf0_hal_adc.h 已定义 ADC_CHANNEL_MAX(=7), 本项目不得再定义同名宏;
 *     ADC 通道总数请使用 BSP 层的 BSP_ADC_CHANNEL_MAX。 */

/** @brief 计算统一ADC物理通道号: BAT1: 0~7, SDADC: 8~15 */
#define SV_ADC_BAT1_PHYSICAL_CH(ch)    ((sv_uint8_t)(ch))
#define SV_ADC_SDADC_PHYSICAL_CH(ch)   ((sv_uint8_t)((ch) + 8))

/** @brief 最大ADC物理通道数 (bat1: 8ch + sdadc: 8ch) */
#define SV_ADC_PHYSICAL_CH_MAX         16

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief ADC分辨率
 */
typedef enum {
    SV_ADC_GROUP0 = 0,     /* ADC0 */
    SV_ADC_GROUP1,          /* ADC1 */
    SV_ADC_GROUP2,         /* ADC2 */
    SV_ADC_GROUP3,         /* ADC3 */
    SV_ADC_GROUP_MAX,        /* ADC3 */
} sv_adc_group_t;

/**
 * @brief ADC分辨率
 */
typedef enum {
    SV_ADC_RESOLUTION_6BIT = 0,     /* 6位分辨率 */
    SV_ADC_RESOLUTION_8BIT,          /* 8位分辨率 */
    SV_ADC_RESOLUTION_10BIT,         /* 10位分辨率 */
    SV_ADC_RESOLUTION_12BIT,         /* 12位分辨率 */
    SV_ADC_RESOLUTION_16BIT,          /* 16位分辨率 */
    SV_ADC_RESOLUTION_20BIT,          /* 20位分辨率 */
    SV_ADC_RESOLUTION_24BIT          /* 24位分辨率 */
} sv_adc_resolution_t;

/**
 * @brief ADC转换模式
 */
typedef enum {
    SV_ADC_MODE_ONESHORT = 0,          /* 单次转换模式 */
    SV_ADC_MODE_PERIOD = 1,          /* 定时转换模式 */
    SV_ADC_MODE_SEQUENCE = 2,          /* 多通道顺序转换模式 */
    SV_ADC_MODE_PREEMPTION = 3           /* 高优先级中断触发转换模式 */
} sv_adc_mode_t;

/**
 * @brief ADC分频值
 */
typedef enum {
    SV_ADC_CLOCK_DRIVER_1 = 1,
    SV_ADC_CLOCK_DRIVER_2,
    SV_ADC_CLOCK_DRIVER_3,
    SV_ADC_CLOCK_DRIVER_4,
    SV_ADC_CLOCK_DRIVER_5,
    SV_ADC_CLOCK_DRIVER_6,
    SV_ADC_CLOCK_DRIVER_7,
    SV_ADC_CLOCK_DRIVER_8,
    SV_ADC_CLOCK_DRIVER_9,
    SV_ADC_CLOCK_DRIVER_10,
    SV_ADC_CLOCK_DRIVER_11,
    SV_ADC_CLOCK_DRIVER_12,
    SV_ADC_CLOCK_DRIVER_13,
    SV_ADC_CLOCK_DRIVER_14,
    SV_ADC_CLOCK_DRIVER_15,
    SV_ADC_CLOCK_DRIVER_16,
} sv_adc_clock_divider_t;
/**
 * @brief ADC触发源
 */
typedef enum {
    SV_ADC_TRIGGER_SOFTWARE = 0,     /* 软件触发 */
    SV_ADC_TRIGGER_TIMER,            /* 定时触发 */
} sv_adc_trigger_t;

/**
 * @brief ADC参考电压源
 */
typedef enum {
    SV_ADC_VREF_INTERNAL = 0,        /* 内部参考电压 */
    SV_ADC_VREF_EXTERNAL,            /* 外部参考电压(VREF+) */
    SV_ADC_VREF_VCC,                 /* 使用VCC/VDD作为参考 */
} sv_adc_vref_source_t;

/**
 * @brief ADC输入模式
 */
typedef enum {
    SV_ADC_INPUT_SINGLE_ENDED = 0,   /* 单端输入 */
    SV_ADC_INPUT_DIFFERENTIAL        /* 差分输入 */
} sv_adc_input_mode_t;

/**
 * @brief ADC通用配置参数 (跨层共享)
 * @note BSP层板级默认值(sv_bsp_adc_default_cfg_t.parm)与Server层通道配置均引用本类型
 */
typedef struct {
    sv_uint8_t              channel;         /* ADC逻辑通道号 */
    sv_adc_resolution_t     resolution;      /* 采样精度（12位/16位） */
    sv_adc_group_t          group;           /* ADC组号 */
    sv_adc_mode_t           mode;            /* 转换模式 */
    sv_adc_clock_divider_t  clk_div;         /* ADC时钟分频 */
    sv_adc_trigger_t        trigger_source;  /* 触发源 */
    sv_uint16_t             sample_time;     /* 采样时间 */
    sv_uint32_t             sample_cycles;   /* 自定义采样周期 */
} sv_adc_cfg_t;

/**
 * @brief ADC状态码
 * @note ADC模块错误码范围: -100 ~ -199
 */
typedef enum {
    SV_ADC_OK = 0,                      /* 操作成功 */
    SV_ADC_ERROR = -100,                /* 通用错误 */
    SV_ADC_ERROR_TIMEOUT = -101,        /* 超时错误 */
    SV_ADC_ERROR_PARAM = -102,          /* 参数错误 */
    SV_ADC_ERROR_NOT_SUPPORTED = -103,  /* 不支持的操作 */
    SV_ADC_ERROR_BUSY = -104,           /* 设备忙 */
    SV_ADC_ERROR_OVERRUN = -105,        /* 数据溢出 */
    SV_ADC_ERROR_NOT_INITIALIZED = -106,/* 未初始化 */
    SV_ADC_ERROR_CHANNEL_INVALID = -107,/* 通道号无效 */
    SV_ADC_ERROR_CONFIG_INVALID = -108, /* 配置信息无效 */
    SV_ADC_ERROR_HARDWARE = -109        /* 硬件错误 */
} sv_adc_err_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* COMMON_ADC_H */
