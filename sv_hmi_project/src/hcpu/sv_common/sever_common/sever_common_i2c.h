/**
 * @file sever_common_i2c.h
 * @brief I2C Server 层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-07-08
 * @note 原无前缀公共类型 (sv_i2c_speed_mode_t / sv_i2c_addressing_t / sv_i2c_err_t)
 *       已按命名规范迁至通用层 common_i2c.h;
 *       本文件保留为 Server 层扩展预留, 当前无 Server 层专属 (sv_server_*) 类型
 */

#ifndef SEVER_COMMON_I2C_H
#define SEVER_COMMON_I2C_H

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
#define EXTERN_SV_SEVER_COMMON_I2C extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* SEVER_COMMON_I2C_H */
