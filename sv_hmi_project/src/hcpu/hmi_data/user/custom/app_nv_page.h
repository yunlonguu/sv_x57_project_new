/**
 * @file app_nv_page.h
 * @brief 投屏显示调度层 (NV = Navigate/cast Video Module)
 *
 * 分层: app_main_page.c → app_nv_page.c → sv_app/app_*_nv.c
 *   对外只暴露 init/loop 两个入口, WiFi/BLE 通道在 loop 内部分发:
 *     - app_nv_init(): 初始化调度状态 (LVGL 线程, app_main_init 中调用)
 *     - app_nv_loop(): 每拍轮询两通道显示, 返回"是否处于投屏中"
 *
 * 状态机切换: custom.c 的 custom_loop() 每拍调 app_nv_loop() (内部取帧上屏),
 *   依据其返回值判定 MAIN↔NV: 仅"有投屏画面在显示"才进 NV 态并挂起主界面;
 *   仅 TCP 连接但首帧未上屏时返回 FALSE, 主界面照常刷新。
 *
 * 上下文: 所有函数都必须在 LVGL 线程调用 (与 custom_loop 同位置)。
 */
#ifndef APP_NV_PAGE_H
#define APP_NV_PAGE_H

#include "common_typedefs.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 初始化投屏调度状态 (幂等) */
void app_nv_init(void);

/** @brief 进入/退出导航投屏界面 (状态机切态时调用) */
void app_nv_enter(void);
void app_nv_exit(void);

/**
 * @brief 投屏轮询 (LVGL 线程每拍调用): 内部分发 WiFi/BLE 通道显示更新
 * @return SV_TRUE: 当前处于投屏中 (主界面应暂停刷新); SV_FALSE: 非投屏
 * @note 只在 NV 态调用; 内部会上屏, 故不可用于纯探测 (探测用 app_nv_is_active)
 */
sv_uint8_t app_nv_loop(void);

/**
 * @brief 只读探测: 是否有投屏会话激活 (不触发上屏, 不改状态)
 * @return SV_TRUE: 处于投屏态; SV_FALSE: 非投屏
 * @note 供 custom_loop 状态机判定 MAIN↔NV 切换; 无副作用。
 */
sv_uint8_t app_nv_is_active(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_NV_PAGE_H */
