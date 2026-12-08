/**
 * @file bsp_common_io_in.h
 * @brief GPIO/IO BSP层输入 (IN) 公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 *
 * @note 无前缀共享类型见 common_io_in.h (GPIO引脚级类型见 common_gpio.h);
 *       Server 层输入类型见 sever_common_io_in.h。
 */

#ifndef BSP_COMMON_IO_IN_H
#define BSP_COMMON_IO_IN_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_gpio.h"
#include "common_io_in.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_COMMON_GPIO_IN extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief IO输入板载默认配置结构体 (统一复用通用配置 sv_io_in_cfg_t)
 * @note 内容与 sv_io_in_cfg_t 一致, 包装一层以便 BSP 层独立扩展而不影响公共类型;
 *       物理引脚号由板级映射表 sv_bsp_io_in_map_t 提供
 */
typedef struct {
    sv_io_in_cfg_t parm;     /* IO输入通用配置参数 */
} sv_bsp_io_in_default_cfg_t;

/**
 * @brief BSP层IO输入引脚ID枚举
 */
typedef enum {
    SV_BSP_IO_IN_CHANNEL0 = 0,    /* IO输入通道0 */
    SV_BSP_IO_IN_CHANNEL1,        /* IO输入通道1 */
    SV_BSP_IO_IN_CHANNEL2,        /* IO输入通道2 */
    SV_BSP_IO_IN_CHANNEL3,        /* IO输入通道3 */
    SV_BSP_IO_IN_CHANNEL4,        /* IO输入通道4 */
    SV_BSP_IO_IN_CHANNEL5,        /* IO输入通道5 */
    SV_BSP_IO_IN_CHANNEL6,        /* IO输入通道6 */
    SV_BSP_IO_IN_CHANNEL7,        /* IO输入通道7 */
    SV_BSP_IO_IN_CHANNEL8,        /* IO输入通道8 */
    SV_BSP_IO_IN_CHANNEL9,        /* IO输入通道9 */
    SV_BSP_IO_IN_CHANNEL10,       /* IO输入通道10 */
    SV_BSP_IO_IN_CHANNEL11,       /* IO输入通道11 */
    SV_BSP_IO_IN_CHANNEL12,       /* IO输入通道12 */
    SV_BSP_IO_IN_CHANNEL13,       /* IO输入通道13 */
    SV_BSP_IO_IN_CHANNEL14,       /* IO输入通道14 */
    SV_BSP_IO_IN_CHANNEL15,       /* IO输入通道15 */
    SV_BSP_IO_IN_CHANNEL16,       /* IO输入通道16 */
    SV_BSP_IO_IN_CHANNEL17,       /* IO输入通道17 */
    SV_BSP_IO_IN_CHANNEL18,       /* IO输入通道18 */
    SV_BSP_IO_IN_CHANNEL19,       /* IO输入通道19 */
    SV_BSP_IO_IN_CHANNEL_MAX      /* 通道总数 */
} sv_bsp_io_in_channel_t;

/**
 * @brief 逻辑通道到物理IO映射配置结构体
 */
typedef struct {
    sv_uint8_t                  logical_channel;    /* 逻辑通道号 */
    sv_uint32_t                 physical_pin;       /* 映射的物理IO */
    sv_bool_t                   is_mapped;          /* 是否已映射 */
} sv_bsp_io_in_map_t;

#ifdef __cplusplus
}
#endif

#endif /* BSP_COMMON_IO_IN_H */
