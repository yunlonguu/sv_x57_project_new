/**
 * @file common_uart.h
 * @brief UART(串口) 通用层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 * @note 本文件只定义与芯片无关的 UART 公共类型(端口号 / 波特率 / 数据位 / 停止位 /
 *       校验 / 流控 / 通用配置 / 错误码), 各层 (HAL/BSP/Server/App) 统一复用
 */

#ifndef COMMON_UART_H
#define COMMON_UART_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_COMMON_UART extern

/* UART默认配置 */
#define UART_DEFAULT_BAUDRATE       115200      /* 默认波特率 */
#define UART_DEFAULT_DATA_BITS      8           /* 默认数据位 */
#define UART_DEFAULT_STOP_BITS      1           /* 默认停止位 */
#define UART_DEFAULT_PARITY         0           /* 默认无校验 */

/* UART缓冲区大小 */
#define UART_RX_BUFFER_SIZE         256         /* 接收缓冲区大小 */
#define UART_TX_BUFFER_SIZE         256         /* 发送缓冲区大小 */

/* FIFO触发水平类型 (SF32LB58X: 与 HPM 保持相同大小) */
typedef sv_uint32_t uart_fifo_trg_lvl_t;

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief UART端口号类型
 */
typedef sv_uint8_t sv_app_uart_port_t;

/**
 * @brief UART波特率枚举
 */
typedef enum {
    SV_UART_BAUDRATE_9600 = 9600,
    SV_UART_BAUDRATE_19200 = 19200,
    SV_UART_BAUDRATE_38400 = 38400,
    SV_UART_BAUDRATE_57600 = 57600,
    SV_UART_BAUDRATE_115200 = 115200,
    SV_UART_BAUDRATE_230400 = 230400,
    SV_UART_BAUDRATE_460800 = 460800,
    SV_UART_BAUDRATE_921600 = 921600
} sv_uart_baudrate_t;

/**
 * @brief UART数据位枚举
 */
typedef enum {
    SV_UART_DATA_BITS_5 = 0,        /* 5位数据位 */
    SV_UART_DATA_BITS_6 = 1,        /* 6位数据位 */
    SV_UART_DATA_BITS_7 = 2,        /* 7位数据位 */
    SV_UART_DATA_BITS_8 = 3         /* 8位数据位 */
} sv_uart_data_bits_t;

/**
 * @brief UART停止位枚举
 */
typedef enum {
    SV_UART_STOP_BITS_1 = 0,        /* 1位停止位 */
    SV_UART_STOP_BITS_1_5 = 1,      /* 1.5位停止位 */
    SV_UART_STOP_BITS_2 = 2         /* 2位停止位 */
} sv_uart_stop_bits_t;

/**
 * @brief UART校验位枚举
 */
typedef enum {
    SV_UART_PARITY_NONE = 0,        /* 无校验 */
    SV_UART_PARITY_ODD = 1,         /* 奇校验 */
    SV_UART_PARITY_EVEN = 2,        /* 偶校验 */
    SV_UART_PARITY_ALWAYS_1 = 3,    /* 校验位总是1 */
    SV_UART_PARITY_ALWAYS_0 = 4     /* 校验位总是0 */
} sv_uart_parity_t;

/**
 * @brief UART流控枚举
 */
typedef enum {
    SV_UART_FLOW_CONTROL_NONE = 0,  /* 无流控 */
    SV_UART_FLOW_CONTROL_RTS = 1,   /* RTS硬件流控 */
    SV_UART_FLOW_CONTROL_CTS = 2,   /* CTS硬件流控 */
    SV_UART_FLOW_CONTROL_RTS_CTS = 3 /* RTS/CTS硬件流控 */
} sv_uart_flow_control_t;

/**
 * @brief UART通用配置结构体 (BSP/Server/App 各层共用)
 * @note 承载单个UART通道的完整配置参数; 各层默认配置结构体统一以本类型作为成员,
 *       避免BSP层与Server层重复定义同构结构体
 */
typedef struct {
    sv_uint8_t               channel;       /* UART逻辑通道号 */
    sv_uint32_t              baudrate;      /* 波特率(bps) */
    sv_uart_data_bits_t      data_bits;     /* 数据位 */
    sv_uart_stop_bits_t      stop_bits;     /* 停止位 */
    sv_uart_parity_t         parity;        /* 校验位 */
    sv_uart_flow_control_t   flow_control;  /* 流控 */
} sv_uart_cfg_t;

/**
 * @brief UART错误码枚举
 * @note 错误码范围: -100 ~ -199 (UART模块专用)
 */
typedef enum {
    SV_UART_OK = 1,                     /* 操作成功 */
    SV_UART_ERROR = -100,               /* 通用错误 */
    SV_UART_NOT_DEFINE = -101,          /* 设备不存在 */
    SV_UART_ERROR_TIMEOUT = -102,       /* 超时错误 */
    SV_UART_ERROR_PARAM = -103,         /* 参数错误 */
    SV_UART_ERROR_BUSY = -104,          /* 设备忙 */
    SV_UART_ERROR_QUEUE_FULL = -105,    /* 队列已满 */
    SV_UART_ERROR_QUEUE_EMPTY = -106,   /* 队列为空 */
    SV_UART_ERROR_OVERRUN = -107,       /* 数据溢出 */
    SV_UART_ERROR_FRAME = -108,         /* 帧错误 */
    SV_UART_ERROR_PARITY = -109,        /* 校验错误 */
    SV_UART_ERROR_NOT_INIT = -110       /* 未初始化 */
} sv_uart_err_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* COMMON_UART_H */
