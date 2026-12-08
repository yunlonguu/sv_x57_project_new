/**
 * @file bsp_common_io_out.h
 * @brief GPIO/IO BSP层输出 (OUT) 公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 *
 * @note 无前缀共享类型见 common_io_out.h (GPIO引脚级类型见 common_gpio.h);
 *       Server 层输出类型见 sever_common_io_out.h。
 */

#ifndef BSP_COMMON_IO_OUT_H
#define BSP_COMMON_IO_OUT_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_gpio.h"
#include "common_io_out.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_COMMON_GPIO_OUT extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief IO输出板载默认配置结构体 (统一复用通用配置 sv_io_out_cfg_t)
 * @note 内容与 sv_io_out_cfg_t 一致, 包装一层以便 BSP 层独立扩展而不影响公共类型;
 *       物理引脚号由板级映射表 sv_bsp_io_out_pin_map_t 提供
 */
typedef struct {
    sv_io_out_cfg_t parm;    /* IO输出通用配置参数 */
} sv_bsp_io_out_default_cfg_t;

/**
 * @brief BSP层IO输出引脚ID枚举
 */
typedef enum {
    SV_BSP_IO_OUT_CHANNEL0 = 0,    /* IO输出通道0 */
    SV_BSP_IO_OUT_CHANNEL1,        /* IO输出通道1 */
    SV_BSP_IO_OUT_CHANNEL2,        /* IO输出通道2 */
    SV_BSP_IO_OUT_CHANNEL3,        /* IO输出通道3 */
    SV_BSP_IO_OUT_CHANNEL4,        /* IO输出通道4 */
    SV_BSP_IO_OUT_CHANNEL5,        /* IO输出通道5 */
    SV_BSP_IO_OUT_CHANNEL6,        /* IO输出通道6 */
    SV_BSP_IO_OUT_CHANNEL7,        /* IO输出通道7 */
    SV_BSP_IO_OUT_CHANNEL8,        /* IO输出通道8 (电源控制) */
    SV_BSP_IO_OUT_CHANNEL9,        /* IO输出通道9 (电源控制) */
    SV_BSP_IO_OUT_CHANNEL10,       /* IO输出通道10 (电源控制) */
    SV_BSP_IO_OUT_CHANNEL11,       /* IO输出通道11 (电源控制) */
    SV_BSP_IO_OUT_CHANNEL_MAX      /* 通道总数 */
} sv_bsp_io_out_channel_t;

/**
 * @brief IO输出引脚映射表结构体
 * @note 此结构体供BSP层内部使用
 */
typedef struct {
    sv_uint8_t             logical_channel; /* 逻辑通道号（模拟通道） */
    sv_uint32_t            physical_pin;    /* 映射的物理IO */
    sv_gpio_pull_t         pull_config;     /* 上下拉配置 */
    sv_gpio_out_type_t     out_type;        /* 开漏输出 */
} sv_bsp_io_out_pin_map_t;

#ifdef __cplusplus
}
#endif

#endif /* BSP_COMMON_IO_OUT_H */
