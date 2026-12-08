/**
 * @file hal_common_pulse_in.h
 * @brief Pulse Input HAL层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 */

#ifndef HAL_COMMON_PULSE_IN_H
#define HAL_COMMON_PULSE_IN_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_pulse_in.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_HAL_COMMON_PULSE_IN extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief HAL层通道初始化配置结构体
 */
typedef struct {
    sv_uint8_t                  logical_ch;         /* 逻辑通道号 */
    sv_uint32_t                 gpio_pin;           /* GPIO引脚 */
    sv_uint8_t                  physical_ch;        /* 统一物理通道号 (0~27), O(1)直接索引资源表 */
    sv_pulse_in_edge_t          edge;               /* 边沿触发类型 */
    sv_pulse_in_mode_t          mode;               /* 工作模式 */
    sv_pulse_in_polarity_t      polarity;           /* 输入极性 */
    sv_pulse_in_filter_mode_t   filter_mode;        /* 滤波模式 */
    sv_uint32_t                 filter_time_us;     /* 滤波时间(us), 0=无滤波 */
} sv_hal_pulse_in_config_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* HAL_COMMON_PULSE_IN_H */
