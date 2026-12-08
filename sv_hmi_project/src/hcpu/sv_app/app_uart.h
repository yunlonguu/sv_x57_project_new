/**
 * @file app_uart.h
 * @brief UART(串口)应用层接口定义
 * @date 2026-07-02
 */

#ifndef APP_UART_H
#define APP_UART_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "sv_server_uart.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_APP_UART extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief UART通道枚举
 */
typedef enum {
    APP_UART_CH_DEBUG = 0,          /* 调试串口 */
    APP_UART_CH_MAX                 /* UART通道个数 */
} app_uart_channel_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化UART模块
 * @details 调用 sv_server_uart_init() 创建内部轮询线程,
 *          并逐个通道初始化与启动。
 */
EXTERN_APP_UART void app_uart_init(void);

/**
 * @brief 初始化UART6模块并创建周期发送线程
 * @details 初始化 UART6 (PB00=RX, PB01=TX) 通道并启动,
 *          内部创建线程, 每 2s 周期发送一段数据。
 */
EXTERN_APP_UART void app_uart6_init(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_UART_H */
