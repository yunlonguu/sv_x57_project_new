/**
 * @file app_rtc.h
 * @brief RTC应用层接口定义
 * @date 2026-09-02
 *
 * @note 调用链: App → Server → BSP → HAL
 * @note 本模块只对外暴露 app_rtc_init() 一个接口:
 *       init 内部完成 Server 层初始化、掉电丢时兜底校时, 并创建
 *       rtc_thread 线程承载周期读取/打印等全部业务逻辑
 */

#ifndef APP_RTC_H
#define APP_RTC_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_rtc.h"
#include "sv_server_rtc.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_APP_RTC extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化RTC应用模块
 * @details 1. 获取 Server 默认配置 → sv_server_rtc_init()
 *          2. 读取当前时间, 非法(掉电丢时/未校时)则写入兜底时间
 *          3. 创建 rtc_thread 线程, 由线程承载周期读取/打印等逻辑
 * @note 由 app_task_init() 在 SV_MODULE_RTC_ENABLE 打开时调用
 */
EXTERN_APP_RTC void app_rtc_init(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_RTC_H */
