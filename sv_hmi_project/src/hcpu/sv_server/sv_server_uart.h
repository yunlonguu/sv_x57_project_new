/**
 * @file sv_server_uart.h
 * @brief UART服务层接口定义
 * @date 2026-04-20
 */

#ifndef SV_SERVER_UART_H
#define SV_SERVER_UART_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "sever_common_uart.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_SERVER_UART extern

/** @brief UART统一调度周期(ms) - 由 sv_server_task 按此周期调用 sv_server_uart_task */
#define SV_SERVER_UART_PERIOD_MS     5U

/** @brief UART轮询任务栈大小(字节) */
#define SV_SERVER_UART_TASK_STACK_SIZE    2048U

/** @brief UART轮询任务优先级 */
#define SV_SERVER_UART_TASK_PRIORITY      11U

/** @brief UART轮询间隔(ms) */
#define SV_SERVER_UART_POLL_INTERVAL_MS   10U

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: Server 层 FIFO 宏 (SV_SERVER_UART_RX/TX_FIFO_SIZE/MASK) 与类型
 *     (sv_server_uart_rx_fifo_t / sv_server_uart_tx_fifo_t /
 *     sv_server_uart_default_cfg_t) 已下移至 sever_common_uart.h,
 *     本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化指定UART通道
 * @param cfg UART配置参数 (输入, 含channel字段)
 * @return SV_UART_OK:成功，其他:失败
 */
EXTERN_SV_SERVER_UART sv_uart_err_t sv_server_uart_channel_init(
    const sv_server_uart_default_cfg_t *cfg);

/**
 * @brief 从Server接收FIFO读取数据
 * @param channel UART通道号 (输入)
 * @param data 数据缓冲区 (输出)
 * @param len 实际读取长度的输出指针 (输出)
 * @return 本次从队列中读取到的字节数 (0=FIFO空)
 */
EXTERN_SV_SERVER_UART sv_uint32_t sv_server_uart_read_msg(sv_uint8_t channel,
                                                            sv_uint8_t *data,
                                                            sv_uint32_t *len);

/**
 * @brief 向Server发送FIFO写入数据
 * @param channel UART通道号 (输入)
 * @param data 数据指针 (输入)
 * @param len 数据长度 (输入)
 * @return 实际写入的字节数
 */
EXTERN_SV_SERVER_UART sv_uint32_t sv_server_uart_write_msg(sv_uint8_t channel,
                                                            const sv_uint8_t *data,
                                                            sv_uint32_t len);

/**
 * @brief 反初始化指定UART通道
 * @param channel UART通道号 (输入)
 * @return SV_UART_OK:成功，其他:失败
 */
EXTERN_SV_SERVER_UART sv_uart_err_t sv_server_uart_deinit(sv_uint8_t channel);

/**
 * @brief 反初始化所有UART通道
 * @return SV_UART_OK:成功，其他:失败
 */
EXTERN_SV_SERVER_UART sv_uart_err_t sv_server_uart_deinit_all(void);

/**
 * @brief 初始化UART服务层（创建内部轮询线程）
 * @return SV_UART_OK:成功，其他:失败
 * @note 应在任何 sv_server_uart_channel_init() 之前调用，仅需调用一次
 */
EXTERN_SV_SERVER_UART sv_uart_err_t sv_server_uart_init(void);

/**
 * @brief 启动所有UART通道
 * @return SV_UART_OK:成功，其他:失败
 */
EXTERN_SV_SERVER_UART sv_uart_err_t sv_server_uart_start(void);

/**
 * @brief 停止所有UART通道
 * @return SV_UART_OK:成功，其他:失败
 */
EXTERN_SV_SERVER_UART sv_uart_err_t sv_server_uart_stop(void);

/**
 * @brief 清空指定通道的FIFO
 * @param channel UART通道号 (输入)
 * @return SV_UART_OK:成功，其他:失败
 */
EXTERN_SV_SERVER_UART sv_uart_err_t sv_server_uart_clear_queue(sv_uint8_t channel);

/**
 * @brief 获取UART板载默认配置
 * @param channel UART通道号
 * @return 默认配置指针，NULL表示通道号无效
 * @note 从BSP层读取默认值并赋值到Server层结构体，类型完全解耦
 */
EXTERN_SV_SERVER_UART const sv_server_uart_default_cfg_t *sv_server_uart_get_default_cfg(sv_uint8_t channel);

/**
 * @brief UART服务层轮询处理函数（单轮）
 * @param period 调度周期(ms)，由统一调度线程传入
 * @note 由统一调度线程(sv_server_task)周期性调用，将BSP数据转发到Server FIFO，同时将TX FIFO下发给BSP。
 *       由各通道的 enabled 标志控制该通道是否参与轮询。
 */
EXTERN_SV_SERVER_UART void sv_server_uart_task(sv_uint32_t period);

#ifdef __cplusplus
}
#endif

#endif /* SV_SERVER_UART_H */
