/**
 * @file bsp_common_uart.h
 * @brief UART BSP层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 */

#ifndef BSP_COMMON_UART_H
#define BSP_COMMON_UART_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_uart.h"
#include "common_gpio.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_COMMON_UART extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief BSP层UART通道枚举
 * @note 定义板载所有UART通道（共4个）
 */
typedef enum {
    SV_BSP_UART_CHANNEL0 = 0,      /* UART通道0 - 调试串口 */
    SV_BSP_UART_CHANNEL1,          /* UART通道1 - 扩展串口1 */
    SV_BSP_UART_CHANNEL2,          /* UART通道2 - 扩展串口2 */
    SV_BSP_UART_CHANNEL_MAX        /* 板载UART通道总数 */
} sv_bsp_uart_channel_t;

/**
 * @brief UART通道完整映射表结构体
 * @note 包含通道的所有配置信息，包括硬件映射和UART参数
 */
typedef struct {
    sv_uint8_t              logical_channel;    /* 逻辑通道号（模拟通道） */
    sv_uint8_t              physical_channel;   /* 物理通道号 */
    sv_uint32_t             tx_pin;             /* TX引脚 */
    sv_gpio_alternate_func_t            tx_func;            /* TX复用功能 */
    sv_uint32_t             rx_pin;             /* RX引脚 */
    sv_gpio_alternate_func_t            rx_func;            /* RX复用功能 */
} sv_bsp_uart_channel_map_t;

/**
 * @brief BSP层UART默认配置结构体 (统一复用通用配置 sv_uart_cfg_t)
 * @note 内容与 sv_uart_cfg_t 一致, 包装一层以便 BSP 层独立扩展而不影响公共类型
 */
typedef struct {
    sv_uart_cfg_t parm;     /* UART通用配置参数 */
} sv_bsp_uart_default_cfg_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* BSP_COMMON_UART_H */
