/**
  ******************************************************************************
  * @file   sv_user_app.h
  * @brief  LCPU App 应用层声明
  *
  * 基于 RT-Thread 原生线程，sv_app_init() 创建 app 线程，
  * 线程内调用 app_task_init() 初始化各模块。
  ******************************************************************************
*/
#ifndef __SV_USER_APP_H__
#define __SV_USER_APP_H__

#include <stdint.h>
#include "sv_common_log.h"


#ifdef __cplusplus
extern "C" {
#endif

/* ========== 线程配置 ========== */

/** App 线程栈大小 (字节) */
#define SV_APP_THREAD_STACK_SIZE    (4 * 1024)

/** App 线程优先级 */
#define SV_APP_THREAD_PRIORITY      25

/* ========== 模块开关 (1: 启用, 0: 禁用) ========== */
#define SV_MODULE_IPC_ENABLE           0

/* ========== 打印宏 ========== */
#define SV_LOG(fmt, ...)  rt_kprintf("[sv_lcpu] " fmt "\r\n", ##__VA_ARGS__)

/* ========== 公共 API ========== */

/**
 * @brief  创建并启动 LCPU App 线程，线程内调用 app_task_init()
 */
void sv_app_init(void);

/**
 * @brief  初始化所有模块 (IPC 等)，由 app 线程内部调用
 */
void app_task_init(void);

#ifdef __cplusplus
}
#endif

#endif /* __SV_USER_APP_H__ */
