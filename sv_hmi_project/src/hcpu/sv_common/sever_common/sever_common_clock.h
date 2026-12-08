/**
 * @file sever_common_clock.h
 * @brief 时钟 Server 层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-23
 * @note 原无前缀公共类型 (sv_clock_err_t / sv_clock_freq_t / sv_clock_source_t /
 *       sv_clock_periph_t) 已按命名规范迁至通用层 common_clock.h;
 *       本文件保留为 Server 层扩展预留, 当前无 Server 层专属 (sv_server_*) 类型
 */

#ifndef SEVER_COMMON_CLOCK_H
#define SEVER_COMMON_CLOCK_H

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
#define EXTERN_SV_SEVER_COMMON_CLOCK extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* SEVER_COMMON_CLOCK_H */
