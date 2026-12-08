/**
 * @file sever_common_pulse_in.h
 * @brief Pulse Input Server 层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-01-14
 * @note 原无前缀公共类型与宏已按命名规范迁至通用层 common_pulse_in.h,
 *       本文件保留 Server 层专属 (sv_server_*) 类型
 */

#ifndef SEVER_COMMON_PULSE_IN_H
#define SEVER_COMMON_PULSE_IN_H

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
#define EXTERN_SV_SEVER_COMMON_PULSE_IN extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief 服务层脉冲输入测量结果（传递给App层）
 */
typedef struct {
    sv_uint8_t  channel;             /* 通道号 */
    sv_uint32_t freq_hz;             /* 频率值（Hz） */
    sv_uint32_t timestamp_ms;        /* 时间戳（毫秒） */
    sv_uint32_t sample_count;        /* 采样次数 */
    sv_bool_t   is_valid;            /* 数据有效性标志 */
} sv_server_pulse_in_result_t;

/**
 * @brief 服务层脉冲输入回调函数类型
 * @param result 测量结果指针
 * @note 回调函数应快速返回，避免耗时操作
 */
typedef void (*sv_server_pulse_in_callback_t)(const sv_server_pulse_in_result_t *result);

/**
 * @brief Server层脉冲输入默认配置结构体 (服务层算法参数 + 通用采集参数)
 * @note 扁平字段为服务层算法专属参数(采样周期/滤波采样次数/滤波器类型/值类型);
 *       parm 为与BSP层共用的公共采集参数 (通道号见 parm.logical_ch);
 *       硬件映射(gpio_pin/physical_ch)为板级专有, 不下发本层
 */
typedef struct {
    sv_uint16_t                 period_ms;      /* 采样周期(ms)           */
    sv_uint16_t                 sample_num;     /* 滤波采样次数           */
    sv_pulse_in_filter_type_t   filter_type;    /* 滤波器类型(服务层算法) */
    sv_pulse_in_value_type_t    value_type;     /* 值类型(原始值/滤波值)  */
    sv_pulse_in_cfg_t           parm;           /* 采集参数(跨层共享)     */
} sv_server_pulse_in_default_cfg_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* SEVER_COMMON_PULSE_IN_H */
