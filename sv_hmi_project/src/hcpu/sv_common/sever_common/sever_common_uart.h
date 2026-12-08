/**
 * @file sever_common_uart.h
 * @brief UART Server 层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-04-09
 * @note 原无前缀公共类型与宏已按命名规范迁至通用层 common_uart.h,
 *       本文件保留 Server 层专属 (sv_server_*) 类型
 */

#ifndef SEVER_COMMON_UART_H
#define SEVER_COMMON_UART_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_uart.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_SEVER_COMMON_UART extern

/** @brief Server层接收FIFO大小(4KB) */
#define SV_SERVER_UART_RX_FIFO_SIZE  (4096U)

/** @brief Server层发送FIFO大小(4KB) */
#define SV_SERVER_UART_TX_FIFO_SIZE  (4096U)

/** @brief Server层接收FIFO掩码 */
#define SV_SERVER_UART_RX_FIFO_MASK  (SV_SERVER_UART_RX_FIFO_SIZE - 1U)

/** @brief Server层发送FIFO掩码 */
#define SV_SERVER_UART_TX_FIFO_MASK  (SV_SERVER_UART_TX_FIFO_SIZE - 1U)

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief Server层UART接收FIFO结构体
 * @note 单生产者(rx_process写入)-单消费者(App层读取)
 */
typedef struct {
    sv_uint8_t                   buffer[SV_SERVER_UART_RX_FIFO_SIZE]; /* 数据区(4KB)     */
    volatile sv_uint16_t         write_index;                         /* 写指针          */
    volatile sv_uint16_t         read_index;                          /* 读指针          */
} sv_server_uart_rx_fifo_t;

/**
 * @brief Server层UART发送FIFO结构体
 * @note 单生产者(App写入)-单消费者(tx_process读取)
 */
typedef struct {
    sv_uint8_t                   buffer[SV_SERVER_UART_TX_FIFO_SIZE]; /* 数据区(4KB)     */
    volatile sv_uint16_t         write_index;                         /* 写指针          */
    volatile sv_uint16_t         read_index;                          /* 读指针          */
} sv_server_uart_tx_fifo_t;

/**
 * @brief Server层UART默认配置结构体 (统一复用通用配置 sv_uart_cfg_t)
 * @note 内容与 sv_uart_cfg_t 一致, 包装一层以便 Server 层独立扩展而不影响公共类型
 */
typedef struct {
    sv_uart_cfg_t parm;     /* UART通用配置参数 */
} sv_server_uart_default_cfg_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* SEVER_COMMON_UART_H */
