/**
 * @file hal_uart.h
 * @brief UART硬件抽象层接口定义
 * @date 2026-04-20
 */

#ifndef SV_HAL_UART_H
#define SV_HAL_UART_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_bsp_common_cfg.h"
#include "common_typedefs.h"
#include "hal_common_uart.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_HAL_UART extern

/* 环形缓冲区大小 */
#define SV_HAL_UART_RING_BUF_SIZE    (2*1024u)

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: HAL 层类型 (sv_hal_uart_channel_t / sv_hal_uart_dma_status_t /
 *     sv_hal_uart_ring_buf_t / sv_hal_uart_config_t) 已上移至 hal_common_uart.h;
 *     uart_fifo_trg_lvl_t 已移至 common_uart.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化UART模块
 * @retval SV_UART_OK 成功
 * @details 复位模块内部软件状态(各通道设备句柄与初始化标记),
 *          应在通道初始化前调用一次;
 *          UART 时钟与设备配置由 hal_uart_channel_init 按通道完成
 */
EXTERN_SV_HAL_UART sv_uart_err_t hal_uart_init(void);

/**
 * @brief 配置并使能单个UART通道(设备查找 + 波特率/数据位/停止位/校验)
 * @param cfg UART通道配置参数 (输入)
 * @return SV_UART_OK:成功，其他:失败
 */
EXTERN_SV_HAL_UART sv_uart_err_t hal_uart_channel_init(const sv_hal_uart_config_t *cfg);

/**
 * @brief 反初始化UART模块
 * @param physical_channel UART物理通道号 (输入)
 * @return SV_UART_OK:成功，其他:失败
 */
EXTERN_SV_HAL_UART sv_uart_err_t hal_uart_deinit(sv_hal_uart_channel_t physical_channel);

/**
 * @brief 启动UART串口
 * @param physical_channel UART物理通道号 (输入)
 * @return SV_UART_OK:成功，其他:失败
 */
EXTERN_SV_HAL_UART sv_uart_err_t hal_uart_start(sv_hal_uart_channel_t physical_channel);

/**
 * @brief 停止UART串口
 * @param physical_channel UART物理通道号 (输入)
 * @return SV_UART_OK:成功，其他:失败
 */
EXTERN_SV_HAL_UART sv_uart_err_t hal_uart_stop(sv_hal_uart_channel_t physical_channel);

/**
 * @brief 发送UART数据
 * @param physical_channel UART物理通道号 (输入)
 * @param data 待发送的数据指针 (输入)
 * @param len 数据长度 (输入)
 * @return 实际发送的字节数，负数表示失败
 */
EXTERN_SV_HAL_UART sv_int32_t hal_uart_write(sv_hal_uart_channel_t physical_channel, sv_uint8_t *data, sv_uint32_t len);

/**
 * @brief 读取UART数据
 * @param physical_channel UART物理通道号 (输入)
 * @param data 接收数据缓冲区指针 (输出)
 * @param len 期望接收的数据长度 (输入)
 * @return 实际读取的数据长度，负数表示失败
 */
EXTERN_SV_HAL_UART sv_int32_t hal_uart_read(sv_hal_uart_channel_t physical_channel, sv_uint8_t *data, sv_uint32_t len);

#ifdef __cplusplus
}
#endif

#endif /* SV_HAL_UART_H */
