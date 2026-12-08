/**
 * @file app_key_ui.h
 * @brief 按键 → HMI 桥接层（状态机式分发）
 *
 * 分层：
 *   app_key.c (App 线程 10ms)
 *     └─ app_key_ui_cb()          只把事件入队, 不碰 LVGL
 *          └─ app_key_ui_process() (LVGL 线程每拍) 状态机分发 → 各按键 handler
 *
 * 硬件按键 (app_key.h):
 *   SK_UP / SK_DOWN / SK_OK / SK_RID
 */
#ifndef APP_KEY_UI_H
#define APP_KEY_UI_H

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 注册按键回调到 app_key 模块 (LVGL 线程调用) */
void app_key_ui_init(void);

/** @brief 消费队列中的按键事件并做状态机分发 (LVGL 线程每拍调用) */
void app_key_ui_process(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_KEY_UI_H */
