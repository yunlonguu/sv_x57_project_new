/**
 * @file sv_common_log.h
 * @brief SV 统一日志管理 — 所有模块通过此头文件获取日志宏
 * @date 2026-07-07
 */

#ifndef SV_COMMON_LOG_H
#define SV_COMMON_LOG_H

#include "sv_bsp_common_cfg.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 信息日志宏 (RT-Thread 使用 rt_kprintf, 其他 OS 使用 printf) */
#if SV_BOARD_OS_TYPE == SV_OS_BACKEND_RTTHREAD
#include <rtthread.h>
#define SV_LOG_INFO(fmt, ...)   rt_kprintf("[sv_app] " fmt "\r\n", ##__VA_ARGS__)
#else
#include <stdio.h>
#define SV_LOG_INFO(fmt, ...)   printf("[sv_app] " fmt "\r\n", ##__VA_ARGS__)
#endif

#ifdef __cplusplus
}
#endif

#endif /* SV_COMMON_LOG_H */
