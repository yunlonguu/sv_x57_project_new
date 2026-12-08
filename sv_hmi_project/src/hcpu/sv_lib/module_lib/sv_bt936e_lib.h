/**
 * @file sv_bt936e_lib.h
 * @brief BT936E蓝牙模组驱动接口定义 (协议层, 基于HAL UART通信)
 * @date 2026-07-07
 */

#ifndef SV_BT936E_LIB_H
#define SV_BT936E_LIB_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "sever_common_bluetooth.h"
#include "hal_uart.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BT936E_LIB            extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief BT936E写操作函数指针类型 (与 HAL UART 写接口同形, 直接填 hal_uart_write)
 * @param[in] physical_channel UART物理通道
 * @param[in] data             待写入数据指针
 * @param[in] len              数据长度(字节)
 * @return 实际写入字节数, 负数表示失败
 */
typedef sv_int32_t (*sv_bt936e_write_fn_t)(sv_hal_uart_channel_t physical_channel,
                                           sv_uint8_t *data,
                                           sv_uint32_t len);

/**
 * @brief BT936E读操作函数指针类型 (与 HAL UART 读接口同形, 直接填 hal_uart_read)
 * @param[in]  physical_channel UART物理通道
 * @param[out] data             接收缓冲区指针
 * @param[in]  len              期望读取长度(字节)
 * @return 实际读取字节数, 负数表示失败 (0=暂无数据)
 */
typedef sv_int32_t (*sv_bt936e_read_fn_t)(sv_hal_uart_channel_t physical_channel,
                                          sv_uint8_t *data,
                                          sv_uint32_t len);

/**
 * @brief BT936E驱动上下文结构体
 * @note  将独立的write/read函数指针和UART物理通道合并为一个结构体,
 *        便于统一管理和多实例扩展
 */
typedef struct {
    sv_bt936e_write_fn_t     write;             /**< 写操作函数指针 (UART) */
    sv_bt936e_read_fn_t      read;              /**< 读操作函数指针 (UART) */
    sv_hal_uart_channel_t    physical_channel;  /**< UART物理通道号        */
} sv_bt936e_ctx_t;

/**
 * @brief BT936E初始化配置
 */
typedef struct {
    sv_bt936e_write_fn_t     write_fn;          /**< 底层写回调 (HAL UART) */
    sv_bt936e_read_fn_t      read_fn;           /**< 底层读回调 (HAL UART) */
    sv_hal_uart_channel_t    physical_channel;  /**< UART物理通道号        */
} sv_bt936e_init_cfg_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化BT936E驱动
 * @param[in] cfg 初始化配置指针 (可为SV_NULL使用默认配置)
 * @retval SV_BT_OK           成功
 * @retval SV_BT_ERROR_PARAM  参数错误
 * @retval SV_BT_ERROR        初始化失败
 * @note 内部保存write/read回调与UART物理通道到s_bt936e_ctx静态实例中;
 *       库不初始化外设, UART 通道由上层(hal_bluetooth_init/BSP)先初始化
 */
EXTERN_SV_BT936E_LIB sv_int32_t sv_bt936e_lib_init(
    const sv_bt936e_init_cfg_t *cfg);

/**
 * @brief 反初始化BT936E驱动
 * @retval SV_BT_OK  成功
 */
EXTERN_SV_BT936E_LIB sv_int32_t sv_bt936e_lib_deinit(void);

/**
 * @brief 获取BT936E驱动上下文指针
 * @return 上下文结构体指针 (只读, 用于查询当前配置状态)
 */
EXTERN_SV_BT936E_LIB const sv_bt936e_ctx_t *sv_bt936e_lib_get_ctx(void);

/**
 * @brief 发送 BT936E 命令 (非阻塞，内部查表生成 AT 命令后通过 ctx.write 发送)
 * @param[in] data 数据帧指针, 格式: [cmd_type(1B)] [params]
 * @param[in] len  数据帧总长度, = 1 + params_len
 * @return 实际发送字节数, 负数表示失败
 * @note 内部从 data[0] 提取 cmd_type 查表映射为 AT 命令字符串
 */
EXTERN_SV_BT936E_LIB sv_int32_t sv_bt936e_lib_write(
    const sv_uint8_t *data, sv_uint32_t len);

/**
 * @brief 从BT936E模组读取数据
 * @param[out] data 接收缓冲区指针
 * @param[in]  len  期望读取长度(字节)
 * @return 实际读取字节数, 负数表示失败 (0=暂无数据)
 */
EXTERN_SV_BT936E_LIB sv_int32_t sv_bt936e_lib_read(
    sv_uint8_t *data, sv_uint32_t len);

#ifdef __cplusplus
}
#endif

#endif /* SV_BT936E_LIB_H */
