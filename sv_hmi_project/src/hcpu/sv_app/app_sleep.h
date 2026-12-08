/**
 * @file app_sleep.h
 * @brief 休眠应用层示例接口
 * @date 2026-08-11
 *
 * @note 调用链: App → Server (sv_server_sleep)
 *       App 层实现 condition_fn + action_fn 两个回调传给 Server 层
 */

#ifndef APP_SLEEP_H
#define APP_SLEEP_H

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
#define EXTERN_APP_SLEEP extern

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 休眠应用层初始化
 * @details 实现 condition_fn + action_fn 回调, 传入 Server 层
 */
EXTERN_APP_SLEEP void app_sleep_init(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_SLEEP_H */
