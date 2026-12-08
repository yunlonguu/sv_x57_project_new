/**
 * @file app_key.h
 * @brief 按键应用层 — SK_UP / SK_DOWN / SK_OK / SK_RID 四路按键
 *
 * @details
 *   硬件引脚:
 *     SK_UP_CHECK   → PA92 (物理GPIO 92)
 *     SK_DOWN_CHECK → PA90 (物理GPIO 90)
 *     SK_OK_CHECK   → PA88 (物理GPIO 88)
 *     SK_RID_CHECK  → PA86 (物理GPIO 86)
 *
 *   调用链: App(app_key) → HAL(hal_gpio)
 *   按键消抖/短按/长按由 sv_mid_key + sv_key_lib 完成。
 *
 * @note
 *   - 按键电路为高有效: 按下为高电平, 未按下为低电平 (内部下拉)。
 *   - app_key_task() 需周期调用 (建议 10ms), 在 App 调度任务中调用。
 */

#ifndef APP_KEY_H
#define APP_KEY_H

#include "common_typedefs.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */

#define EXTERN_APP_KEY  extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief 按键编号
 */
typedef enum {
    APP_KEY_ID_SK_UP = 0,       /* SK_UP   按键 */
    APP_KEY_ID_SK_DOWN,         /* SK_DOWN 按键 */
    APP_KEY_ID_SK_OK,           /* SK_OK   按键 */
    APP_KEY_ID_SK_RID,          /* SK_RID  按键 */
    APP_KEY_ID_MAX
} app_key_id_t;

/**
 * @brief 按键事件类型
 */
typedef enum {
    APP_KEY_EVT_RELEASE = 0,    /* 松开 */
    APP_KEY_EVT_SHORT,          /* 短按 */
    APP_KEY_EVT_LONG,           /* 长按 */
    APP_KEY_EVT_REPEAT          /* 长按重复 */
} app_key_evt_t;

/* 兼容旧命名: 按下 == 短按 */
#define APP_KEY_EVT_PRESS   APP_KEY_EVT_SHORT

/**
 * @brief 按键事件回调
 * @param[in] id  按键编号
 * @param[in] evt 事件类型 (短按/长按/重复)
 * @note 在 app_key_task() 调用上下文执行 (App 线程), 不要做耗时操作;
 *       需要操作 LVGL 时只置标志, 由 LVGL 线程消费。
 */
typedef void (*app_key_callback_t)(app_key_id_t id, app_key_evt_t evt);

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化按键模块
 * @note 直接调用 hal_gpio_init() 把四路按键配置为输入 (内部下拉, 高有效),
 *       并初始化 sv_mid_key 状态机 (10ms 扫描周期)。
 */
EXTERN_APP_KEY void app_key_init(void);

/**
 * @brief 按键轮询处理 (推进状态机并回调)
 * @note 需在 App 调度任务中周期调用 (建议 10ms 一次)。
 */
EXTERN_APP_KEY void app_key_task(void);

/**
 * @brief 注册按键事件回调
 * @param[in] cb 回调函数; 传 SV_NULL 取消注册
 */
EXTERN_APP_KEY void app_key_set_callback(app_key_callback_t cb);



#ifdef __cplusplus
}
#endif

#endif /* APP_KEY_H */
