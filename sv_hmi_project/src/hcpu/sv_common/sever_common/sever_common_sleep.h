/**
 * @file sever_common_sleep.h
 * @brief 休眠/唤醒 Server 层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-08-11
 * @note 原无前缀公共类型与宏已按命名规范迁至通用层 common_sleep.h,
 *       本文件保留 Server 层专属 (sv_server_*) 类型
 */

#ifndef SEVER_COMMON_SLEEP_H
#define SEVER_COMMON_SLEEP_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_sleep.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_SEVER_COMMON_SLEEP extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief Server层休眠默认配置结构体（独立定义，含通道号及运行时参数）
 * @note 与BSP层类型解耦
 */
typedef struct {
    sv_uint8_t              channel;        /* 休眠唤醒逻辑通道号 */
    sv_sleep_mode_t         mode;           /* 休眠方式 (common_sleep.h: sv_sleep_mode_t) */
    sv_sleep_wakeup_src_t   wakeup_src;     /* 唤醒源类型 (common_sleep.h: sv_sleep_wakeup_src_t) */
    sv_uint8_t              wakeup_mode;    /* 唤醒触发模式 (common_sleep.h: sv_sleep_wakeup_mode_t) */
} sv_server_sleep_default_cfg_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* SEVER_COMMON_SLEEP_H */
