/**
 * @file bsp_common_pulse_in.h
 * @brief Pulse Input BSP层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 */

#ifndef BSP_COMMON_PULSE_IN_H
#define BSP_COMMON_PULSE_IN_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_pulse_in.h"
#include "common_gpio.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_COMMON_PULSE_IN extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief BSP层脉冲输入通道枚举
 */
typedef enum {
    BSP_PULSE_IN_CHANNEL0 = 0,   /* 脉冲输入通道0 */
    BSP_PULSE_IN_CHANNEL1,       /* 脉冲输入通道1 */
    BSP_PULSE_IN_CHANNEL2,       /* 脉冲输入通道2 */
    BSP_PULSE_IN_CHANNEL3,       /* 脉冲输入通道3 */
    BSP_PULSE_IN_CHANNEL_MAX     /* 板载脉冲输入通道总数：4个 */
} sv_bsp_pulse_in_channel_t;

/**
 * @brief 脉冲输入引脚映射表结构体
 * @note 此结构体供BSP层内部使用, 仅描述"逻辑通道 → 硬件引脚/物理通道"的映射关系;
 *       工作模式/边沿/极性/滤波等采集参数由 BSP 默认配置提供
 *       (sv_bsp_pulse_in_get_default_cfg), 不再随映射表下发
 */
typedef struct {
    sv_uint32_t                 logical_ch;     /* 逻辑通道 */
    sv_uint32_t                 gpio_pin;       /* 引脚 */
    sv_gpio_alternate_func_t    gpio_func;      /* GPIO复用功能 */
    sv_uint8_t                  physical_ch;    /* 统一物理通道号 (0~31), O(1)资源表索引 */
} sv_bsp_pulse_in_map_t;

/**
 * @brief BSP层脉冲输入通道配置结构体（板级默认配置 + channel_init 入参 共用）
 * @note 采集参数统一复用公共层 sv_pulse_in_cfg_t (parm);
 *       硬件映射(引脚/物理通道)由板级映射表 sv_bsp_pulse_in_map_t 按 logical_ch 匹配提供
 *       (见 sv_bsp_pulse_in_cfg.c), 不随本结构体下发
 */
typedef struct {
    sv_pulse_in_cfg_t parm;         /* 采集参数(跨层共享) */
} sv_bsp_pulse_in_default_cfg_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* BSP_COMMON_PULSE_IN_H */
