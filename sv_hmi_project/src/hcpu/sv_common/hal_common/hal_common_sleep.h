/**
 * @file hal_common_sleep.h
 * @brief 休眠 HAL层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 */

#ifndef HAL_COMMON_SLEEP_H
#define HAL_COMMON_SLEEP_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_sleep.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_HAL_COMMON_SLEEP extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief HAL层休眠物理通道枚举
 * @note  枚举值直接作为 s_sleep_resource[] 数组下标，必须与物理通道一一对应
 */
typedef enum {
    SV_HAL_SLEEP_CHANNEL_0 = 0,     /* PIN0  (PB54) */
    SV_HAL_SLEEP_CHANNEL_1,         /* PIN1  (PB55) */
    SV_HAL_SLEEP_CHANNEL_2,         /* PIN2  (PB56) */
    SV_HAL_SLEEP_CHANNEL_3,         /* PIN3  (PB57) */
    SV_HAL_SLEEP_CHANNEL_4,         /* PIN4  (PB58) */
    SV_HAL_SLEEP_CHANNEL_5,         /* PIN5  (PB59) */
    SV_HAL_SLEEP_CHANNEL_6,         /* PIN6  (PA64) */
    SV_HAL_SLEEP_CHANNEL_7,         /* PIN7  (PA65) */
    SV_HAL_SLEEP_CHANNEL_8,         /* PIN8  (PA66) */
    SV_HAL_SLEEP_CHANNEL_9,         /* PIN9  (PA67) */
    SV_HAL_SLEEP_CHANNEL_10,        /* PIN10 (PA68) */
    SV_HAL_SLEEP_CHANNEL_11,        /* PIN11 (PA69) */
    SV_HAL_SLEEP_CHANNEL_MAX
} sv_hal_sleep_channel_t;

/**
 * @brief HAL层休眠配置结构体
 */
typedef struct {
    sv_uint8_t              physical_channel; /* 休眠唤醒物理通道号 */
    sv_sleep_mode_t         mode;             /* 休眠方式 (common_sleep.h: sv_sleep_mode_t) */
    sv_sleep_wakeup_src_t   wakeup_src;       /* 唤醒源类型 (common_sleep.h: sv_sleep_wakeup_src_t) */
    sv_uint8_t              wakeup_mode;      /* 唤醒触发模式 (common_sleep.h: sv_sleep_wakeup_mode_t) */
} sv_hal_sleep_config_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* HAL_COMMON_SLEEP_H */
