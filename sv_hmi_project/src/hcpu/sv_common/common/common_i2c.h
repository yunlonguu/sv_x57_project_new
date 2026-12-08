/**
 * @file common_i2c.h
 * @brief I2C 通用层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 * @note 本文件只定义与芯片无关的 I2C 公共类型(速度模式 / 寻址模式 / 错误码),
 *       各层 (HAL/BSP/Server) 统一复用
 */

#ifndef COMMON_I2C_H
#define COMMON_I2C_H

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
#define EXTERN_SV_COMMON_I2C extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief I2C速度模式枚举
 */
typedef enum {
    SV_I2C_MODE_NORMAL     = 100,     /* 标准模式: 100kHz     */
    SV_I2C_MODE_FAST       = 400,     /* 快速模式: 400kHz     */
    SV_I2C_MODE_FAST_PLUS  = 1000,    /* 快速+模式: 1MHz      */
} sv_i2c_speed_mode_t;

/**
 * @brief I2C寻址模式枚举
 */
typedef enum {
    SV_I2C_ADDR_7BIT  = 0,            /* 7位地址模式 */
    SV_I2C_ADDR_10BIT = 1,            /* 10位地址模式 */
} sv_i2c_addressing_t;

/**
 * @brief I2C错误码枚举
 * @note 错误码范围: -100 ~ -199 (I2C模块专用)
 */
typedef enum {
    SV_I2C_OK                = 0,     /* 操作成功            */
    SV_I2C_ERROR             = -100,  /* 通用错误            */
    SV_I2C_ERROR_TIMEOUT     = -101,  /* 超时错误            */
    SV_I2C_ERROR_PARAM       = -102,  /* 参数错误            */
    SV_I2C_ERROR_BUSY        = -103,  /* 总线忙              */
    SV_I2C_ERROR_NACK        = -104,  /* 从机无应答(NACK)    */
    SV_I2C_ERROR_ARBITRATION = -105,  /* 仲裁丢失            */
    SV_I2C_ERROR_NOT_INIT    = -106   /* 未初始化            */
} sv_i2c_err_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* COMMON_I2C_H */
