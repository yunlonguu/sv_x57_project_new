/**
  ******************************************************************************
  * @file   sv_user_app.h
  * @brief  HCPU App 应用线程声明
  *
  * 基于 sv_os 协作式调度器，由 sv_os_run() 统一管理 1ms 周期调度。
  ******************************************************************************
*/
#ifndef __SV_USER_APP_H__
#define __SV_USER_APP_H__

#include <stdint.h>
#include "common_log.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ========== 线程配置 ========== */

/** App 线程栈大小 (字节) */
#define SV_APP_THREAD_STACK_SIZE    (32 * 1024)

/** App 线程优先级
 *  @note 必须高于 LVGL 渲染线程(SV_SERVER_LCD_LVGL_PRIORITY=20) 与 IPC 线程(20)，
 *        否则 sv_os_run() 的 1ms 轮询循环会被高优先级线程抢占拉长，
 *        导致所有 sv_os 周期任务(如 app_task2000ms)实际周期 > 配置值。
 *        当前 15 高于 20，仍低于关键硬件线程(ADC=10/UART=11)。
 */
#define SV_APP_THREAD_PRIORITY      5

/* ========== 外设独立线程配置 ========== */
/** ADC 线程栈大小 (字节) */
#define SV_ADC_THREAD_STACK_SIZE    (4 * 1024)

/** ADC 线程优先级 */
#define SV_ADC_THREAD_PRIORITY      26

/** PWM 线程栈大小 (字节) */
#define SV_PWM_THREAD_STACK_SIZE    (2 * 1024)

/** PWM 线程优先级 */
#define SV_PWM_THREAD_PRIORITY      28

/** CAN 线程栈大小 (字节) */
#define SV_CAN_THREAD_STACK_SIZE    (4 * 1024)

/** CAN 线程优先级 */
#define SV_CAN_THREAD_PRIORITY      29

/** UART 线程栈大小 (字节) */
#define SV_UART_THREAD_STACK_SIZE   (4 * 1024)

/** UART 线程优先级 */
#define SV_UART_THREAD_PRIORITY     30

/** IPC 线程栈大小 (字节) */
#define SV_IPC_THREAD_STACK_SIZE    (2 * 1024)

/** IPC 线程优先级 */
#define SV_IPC_THREAD_PRIORITY      20

/* ========== 模块测试开关 (1: 启用, 0: 禁用) ========== */
#define SV_MODULE_GPIO_ENABLE          1
#define SV_MODULE_KEY_ENABLE           1   /* 按键 App (SK_UP/SK_DOWN/SK_OK/SK_RID, 依赖 GPIO io_in 服务) */
#define SV_MODULE_PWM_ENABLE           0  /* x57 SConscript 已排除 app_pwm.c (58x 专有外设) */
#define SV_MODULE_ADC_ENABLE           0
#define SV_MODULE_CAN_ENABLE           0
#define SV_MODULE_UART_ENABLE          0
#define SV_MODULE_IPC_ENABLE           0
#define SV_MODULE_BT_ENABLE            0  /* 经典蓝牙 App (Server 层): HFP/A2DP/PBAP/AT 命令等 */
#define SV_MODULE_BLE_ENABLE           0  /* BLE 投屏 (app_ble): 与 SV_MODULE_WIFI_ENABLE 互斥 */
#define SV_MODULE_WIFI_ENABLE          1   /* WiFi 投屏 (app_wifi_nv): 自建 SoftAP + TCP :2025 收流 + LVGL 上屏 */
#define SV_MODULE_WIFI_AP_ENABLE       0   /* 独立 SoftAP 模块 (app_wifi_ap): 与 app_wifi_nv 互斥, 二者不可同时启用 */
#define SV_MODULE_WIFI_P2P_AP_ENABLE   0   /* WiFi P2P GO: 与 SoftAP 三模式互斥, 本次关闭 */
#define SV_MODULE_WIFI_UART_BT_ENABLE  0  /* WiFi/BT 模组 UART 指令验证 (UART6 PB47/PB48) */
#define SV_MODULE_PULSE_IN_ENABLE      0   /* 脉冲输入 (车速) App 示例 */
#define SV_MODULE_SLEEP_ENABLE          0  /* 休眠/唤醒 App 示例 (app_sleep)           */
#define SV_MODULE_RTC_ENABLE            0  /* RTC 模块 App 示例 (app_rtc)              */
#define SV_MODULE_HMI_ENABLE            1  /* HMI 显示 App 示例 (app_hmi, 调 Server 层 LCD) */



/* ========== 打印宏 ========== */
/* ============================= */

/**
 * @brief  创建并启动 App 应用线程，线程内调用 sv_os_run() 进行调度
 */
void sv_app_init(void);

/**
 * @brief  初始化所有 sv_os 定时任务 (由 sv_app_thread_entry 内部调用)
 */
void app_task_init(void);



#ifdef __cplusplus
}
#endif

#endif /* __SV_USER_APP_H__ */
