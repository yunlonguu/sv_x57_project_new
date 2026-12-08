/**
 * @file sv_bsp_uart.h
 * @brief UART板级支持包接口定义
 * @date 2026-04-20
 */

#ifndef SV_BSP_UART_H
#define SV_BSP_UART_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_uart.h"
#include "bsp_common_uart.h"
#include "sv_bsp_uart_cfg.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_UART extern

/* UART BSP层 FIFO/缓冲区大小定义 */
#define SV_BSP_UART_RX_BUFFER_SIZE          (256U)  /* RX FIFO大小 */
#define SV_BSP_UART_TX_BUFFER_SIZE          (256U)  /* TX FIFO大小 */

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: BSP 层类型 (sv_bsp_uart_default_cfg_t / sv_bsp_uart_channel_t /
 *     sv_bsp_uart_channel_map_t) 已上移至 bsp_common_uart.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 配置UART串口
 * @param config UART配置参数 (输入)
 * @return SV_UART_OK:成功，其他:失败
 */
EXTERN_SV_BSP_UART sv_uart_err_t sv_bsp_uart_channel_init(const sv_bsp_uart_default_cfg_t *config);

/**
 * @brief 启动指定UART通道
 * @param channel UART通道号 (输入)
 * @return SV_UART_OK:成功，其他:失败
 */
EXTERN_SV_BSP_UART sv_uart_err_t sv_bsp_uart_start(sv_uint8_t channel);

/**
 * @brief 停止指定UART通道
 * @param channel UART通道号 (输入)
 * @return SV_UART_OK:成功，其他:失败
 */
EXTERN_SV_BSP_UART sv_uart_err_t sv_bsp_uart_stop(sv_uint8_t channel);

/**
 * @brief 反初始化单个UART通道
 * @param channel UART通道号 (输入)
 * @return SV_UART_OK:成功，其他:失败
 */
EXTERN_SV_BSP_UART sv_uart_err_t sv_bsp_uart_deinit(sv_uint8_t channel);

/**
 * @brief 获取UART板载默认配置
 * @param channel UART通道号
 * @return 默认配置指针，NULL表示通道号无效
 * @note 不同通道可拥有独立的默认配置
 */
EXTERN_SV_BSP_UART const sv_bsp_uart_default_cfg_t *sv_bsp_uart_get_default_cfg(sv_uint8_t channel);

/**
 * @brief 发送UART数据
 * @param channel UART逻辑通道号 (输入)
 * @param data 待发送数据指针 (输入)
 * @param len 待发送数据长度 (输入)
 * @return 实际发送的字节数，负数表示失败
 */
EXTERN_SV_BSP_UART sv_int32_t sv_bsp_uart_write(sv_uint8_t channel, const sv_uint8_t *data, sv_uint32_t len);

/**
 * @brief 接收UART数据
 * @param channel UART逻辑通道号 (输入)
 * @param data 接收数据缓冲区指针 (输出)
 * @param len 期望接收的数据长度 (输入)
 * @return 实际接收的字节数，0表示无数据，负数表示失败
 */
EXTERN_SV_BSP_UART sv_int32_t sv_bsp_uart_read(sv_uint8_t channel, sv_uint8_t *data, sv_uint32_t len);

#ifdef __cplusplus
}
#endif

#endif /* SV_BSP_UART_H */
