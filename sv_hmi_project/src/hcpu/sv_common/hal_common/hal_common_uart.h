/**
 * @file hal_common_uart.h
 * @brief UART HAL层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 */

#ifndef HAL_COMMON_UART_H
#define HAL_COMMON_UART_H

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
#define EXTERN_SV_HAL_COMMON_UART extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief HAL层UART物理通道枚举
 * @note  枚举值直接作为 s_uart_resource[] 数组下标，必须与物理通道一一对应
 */
typedef enum {
    SV_HAL_UART_CHANNEL_0 = 0,
    SV_HAL_UART_CHANNEL_1 = 1,
    SV_HAL_UART_CHANNEL_2 = 2,
    SV_HAL_UART_CHANNEL_3 = 3,
    SV_HAL_UART_CHANNEL_4 = 4,
    SV_HAL_UART_CHANNEL_5 = 5,
    SV_HAL_UART_CHANNEL_6 = 6,
    SV_HAL_UART_CHANNEL_7 = 7,
    SV_HAL_UART_CHANNEL_MAX
} sv_hal_uart_channel_t;

/**
 * @brief HAL层UART DMA传输状态枚举
 */
typedef enum {
    SV_HAL_UART_DMA_STATUS_RX_COMPLETE = 0,
    SV_HAL_UART_DMA_STATUS_RX_ERROR = 1,
    SV_HAL_UART_DMA_STATUS_RX_ABORT = 2,
    SV_HAL_UART_DMA_STATUS_TX_COMPLETE = 3,
    SV_HAL_UART_DMA_STATUS_TX_ERROR = 4,
    SV_HAL_UART_DMA_STATUS_TX_ABORT = 5
} sv_hal_uart_dma_status_t;

/**
 * @brief UART环形缓冲区结构体 (全部动态分配)
 * @note  用于未来DMA/中断驱动接收/发送，当前为预留
 */
typedef struct {
    /* RX环形缓冲区 (接收) — 动态分配 */
    sv_uint8_t *rx_buffer;                              /* RX缓冲区指针（init时sv_malloc） */
    sv_uint32_t rx_buffer_size;                         /* RX缓冲区实际大小 */
    sv_uint32_t rx_read_index;                          /* RX读指针(索引) */
    sv_uint32_t rx_write_index;                         /* RX写指针(索引) */
    sv_uint32_t rx_data_count;                          /* RX当前数据数量 */

    /* TX环形缓冲区 (发送) — 动态分配 */
    sv_uint8_t *tx_buffer;                              /* TX缓冲区指针（init时sv_malloc） */
    sv_uint32_t tx_buffer_size;                         /* TX缓冲区实际大小 */
    sv_uint32_t tx_read_index;                          /* TX读指针(索引) */
    sv_uint32_t tx_write_index;                         /* TX写指针(索引) */
    sv_uint32_t tx_data_count;                          /* TX当前数据数量 */
} sv_hal_uart_ring_buf_t;

/**
 * @brief HAL层UART配置结构体
 */
typedef struct {
    sv_hal_uart_channel_t   physical_channel;     /* 物理通道号（直接对应s_uart_resource下标） */
    sv_uint32_t             baudrate;             /* 波特率 */
    sv_uart_data_bits_t     data_bits;            /* 数据位 */
    sv_uart_stop_bits_t     stop_bits;            /* 停止位 */
    sv_uart_parity_t        parity;               /* 校验位 */
    sv_uart_flow_control_t  flow_control;         /* 流控 */
    sv_bool_t               fifo_enable;          /* FIFO使能 */
    uart_fifo_trg_lvl_t     rx_fifo_level;        /* RX FIFO触发水平 */
    uart_fifo_trg_lvl_t     tx_fifo_level;        /* TX FIFO触发水平 */
    sv_bool_t               dma_enable;           /* DMA使能 */
} sv_hal_uart_config_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* HAL_COMMON_UART_H */
