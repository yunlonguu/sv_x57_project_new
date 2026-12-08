/**
 * @file bsp_common_pwm.h
 * @brief PWM BSP层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 */

#ifndef BSP_COMMON_PWM_H
#define BSP_COMMON_PWM_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_pwm.h"
#include "common_gpio.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_COMMON_PWM extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief BSP层PWM输出通道ID枚举
 * @note 定义板载所有PWM输出通道（共8个）
 */
typedef enum {
    BSP_PWM_OUT_CHANNEL0 = 0,  /* PWM输出通道0 */
    BSP_PWM_OUT_CHANNEL1,      /* PWM输出通道1 */
    BSP_PWM_OUT_CHANNEL2,      /* PWM输出通道2 */
    BSP_PWM_OUT_CHANNEL3,      /* PWM输出通道3 */
    BSP_PWM_OUT_CHANNEL4,      /* PWM输出通道4 */
    BSP_PWM_OUT_CHANNEL5,      /* PWM输出通道5 */
    BSP_PWM_OUT_CHANNEL6,      /* PWM输出通道6 */
    BSP_PWM_OUT_CHANNEL7,      /* PWM输出通道7 */
    BSP_PWM_OUT_CHANNEL_MAX    /* 通道总数：8 */
} sv_bsp_pwm_out_channel_t;

/**
 * @brief PWM输出通道完整映射表结构体（全量预定义）
 * @note 包含通道的硬件映射和静态PWM电气参数
 *       频率和占空比属于运行时参数，不在此映射表定义
 */
typedef struct {
    sv_uint8_t                 logical_ch;    /* 逻辑通道号 */
    sv_uint8_t                 physical_ch;   /* 统一物理通道号 (0~27), O(1)资源表索引 */
    sv_uint32_t                gpio_pin;      /* GPIO引脚 */
    sv_gpio_alternate_func_t   gpio_func;     /* GPIO复用功能 (BSP层GPIO初始化使用) */
    sv_pwm_polarity_t          polarity;      /* 输出极性 */
    sv_pwm_align_t             align_mode;    /* 对齐模式 */
    sv_pwm_mode_t              work_mode;     /* 工作模式 */
} sv_bsp_pwm_out_channel_map_t;

/**
 * @brief PWM输出信息结构体
 */
typedef struct {
    sv_uint8_t  channel;       /* PWM通道(0-N) */
    sv_uint32_t frequency_hz;  /* PWM频率(Hz) */
    sv_uint16_t duty_cycle;    /* 占空比(0-100, 表示0%-100%) */
} sv_bsp_pwm_out_info_t;

/**
 * @brief BSP层PWM默认配置结构体 (统一复用通用配置 sv_pwm_cfg_t)
 * @note 内容与 sv_pwm_cfg_t 一致, 包装一层以便 BSP 层独立扩展而不影响公共类型;
 *       频率/占空比来自板级默认宏, 其余电气参数来自通道配置宏
 */
typedef struct {
    sv_pwm_cfg_t parm;      /* PWM通用配置参数 */
} sv_bsp_pwm_out_default_cfg_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* BSP_COMMON_PWM_H */
