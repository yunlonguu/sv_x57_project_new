/**
 * @file app_ui_perf.h
 * @brief FPS/CPU 计算模块 (只计算, 不显示)
 *
 * 分层：
 *   app_ui_perf.c  计算 FPS/CPU (每秒更新缓存)
 *     └─ app_ui_perf_get_fps() / app_ui_perf_get_cpu()  各界面取值自行显示
 *
 * FPS 来源: g_lvgl_thread_fps (sv_server_lcd.c 每秒统计的 LVGL 线程循环次数)
 * CPU 来源: cpu_get_usage() (SDK cpu_usage_profiler, USING_CPU_USAGE_PROFILER=1)
 */
#ifndef APP_UI_PERF_H
#define APP_UI_PERF_H

#include <stdint.h>
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 初始化性能计算模块 (LVGL 线程, custom_init 中调用) */
void app_ui_perf_init(void);

/** @brief 周期更新 (LVGL 线程每拍调用, 内部 1s 节流) */
void app_ui_perf_loop(uint32_t delta_ms);

/** @brief 获取最新 FPS (LVGL 线程每秒循环次数) */
uint32_t app_ui_perf_get_fps(void);

/** @brief 获取最新 CPU 占用率 (0~100 %) */
uint32_t app_ui_perf_get_cpu(void);

/**
 * @brief 把当前 FPS/CPU 显示到指定 label (显示动作由各界面调用)
 * @param[in] fps_label FPS 文本控件 (NULL 跳过)
 * @param[in] cpu_label CPU 文本控件 (NULL 跳过)
 */
void app_ui_perf_show(lv_obj_t *fps_label, lv_obj_t *cpu_label);

#ifdef __cplusplus
}
#endif

#endif /* APP_UI_PERF_H */
