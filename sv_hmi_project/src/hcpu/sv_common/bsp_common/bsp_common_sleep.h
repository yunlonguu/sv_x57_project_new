/**
 * @file bsp_common_sleep.h
 * @brief 休眠 BSP层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 */

#ifndef BSP_COMMON_SLEEP_H
#define BSP_COMMON_SLEEP_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_sleep.h"
#include "common_gpio.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_COMMON_SLEEP extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief BSP层休眠唤醒通道枚举 (0~7)
 */
typedef enum {
    SV_BSP_SLEEP_WAKEUP_CH0 = 0,   /* 唤醒通道0 */
    SV_BSP_SLEEP_WAKEUP_CH1,       /* 唤醒通道1 */
    SV_BSP_SLEEP_WAKEUP_CH2,       /* 唤醒通道2 */
    SV_BSP_SLEEP_WAKEUP_CH3,       /* 唤醒通道3 */
    SV_BSP_SLEEP_WAKEUP_CH4,       /* 唤醒通道4 */
    SV_BSP_SLEEP_WAKEUP_CH5,       /* 唤醒通道5 */
    SV_BSP_SLEEP_WAKEUP_CH6,       /* 唤醒通道6 */
    SV_BSP_SLEEP_WAKEUP_CH7,       /* 唤醒通道7 */
    SV_BSP_SLEEP_WAKEUP_CH_MAX     /* 板载唤醒通道总数 */
} sv_bsp_sleep_wakeup_ch_t;

/**
 * @brief 休眠唤醒通道完整映射表结构体
 * @note 包含唤醒通道的硬件映射和休眠参数
 */
typedef struct {
    sv_uint8_t              logical_ch;     /* 逻辑通道号 */
    sv_uint8_t              physical_ch;    /* 物理通道号 */
    sv_sleep_mode_t         mode;           /* 休眠方式 (common_sleep.h: sv_sleep_mode_t) */
    sv_uint8_t              wakeup_mode;    /* 唤醒触发模式 (common_sleep.h: sv_sleep_wakeup_mode_t) */
    sv_uint32_t             gpio_pin;       /* 物理引脚号 (RT-Thread pin, PB59=155) */
    sv_gpio_pull_t          gpio_pull;      /* 引脚上下拉 (common_gpio.h: sv_gpio_pull_t) */
} sv_bsp_sleep_wakeup_map_t;

/**
 * @brief BSP层休眠默认配置结构体（独立定义，含运行时参数）
 * @note 与映射表结构体 sv_bsp_sleep_wakeup_map_t 解耦
 */
typedef struct {
    sv_uint8_t              channel;        /* 休眠唤醒通道号 (sv_bsp_sleep_wakeup_ch_t) */
    sv_sleep_mode_t         mode;           /* 休眠方式 (common_sleep.h: sv_sleep_mode_t) */
    sv_sleep_wakeup_src_t   wakeup_src;     /* 唤醒源类型 (common_sleep.h: sv_sleep_wakeup_src_t) */
    sv_uint8_t              wakeup_mode;    /* 唤醒触发模式 (common_sleep.h: sv_sleep_wakeup_mode_t) */
} sv_bsp_sleep_default_cfg_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* BSP_COMMON_SLEEP_H */
