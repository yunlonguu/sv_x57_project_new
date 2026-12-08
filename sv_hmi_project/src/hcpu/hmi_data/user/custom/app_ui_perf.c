/**
 * @file app_ui_perf.c
 * @brief FPS/CPU 计算模块 (只计算, 不显示)
 *
 * FPS: g_lvgl_thread_fps (sv_server_lcd.c 每秒统计)
 * CPU: cpu_get_usage() (SDK cpu_usage_profiler)
 * 内部每秒刷新缓存一次, 各界面通过 getter 取值自行显示。
 */
#include "app_ui_perf.h"
#include "app_ui_optimize_api.h"        /* UI 优化公共 API */
#include <stdint.h>
#include <stdio.h>
#include "cpu_usage_profiler.h"         /* cpu_get_usage() */

/** @brief LVGL 线程 FPS, 由 sv_server_lcd.c 每秒统计 */
extern volatile uint32_t g_lvgl_thread_fps;

#define PERF_UPDATE_MS   (1000U)
#define FPS_DISPLAY_MAX  (60U)     /* FPS 显示上限 (刷新率 60Hz, 显示不超过 60) */

typedef struct {
    uint32_t fps;
    uint32_t cpu;        /* 0~100 % */
    uint32_t accum_ms;
    uint8_t  inited;
} app_ui_perf_ctx_t;

static app_ui_perf_ctx_t s_perf = { 0U };

void app_ui_perf_init(void)
{
    if (s_perf.inited != 0U) return;
    s_perf.inited   = 1U;
    s_perf.fps      = 0U;
    s_perf.cpu      = 0U;
    s_perf.accum_ms = 0U;
}

void app_ui_perf_loop(uint32_t delta_ms)
{
    if (s_perf.inited == 0U) return;

    s_perf.accum_ms += delta_ms;
    if (s_perf.accum_ms < PERF_UPDATE_MS) {
        return;
    }
    s_perf.accum_ms %= PERF_UPDATE_MS;

    /* FPS: 读 LVGL 线程每秒循环次数, 显示钳位到 60 */
    s_perf.fps = g_lvgl_thread_fps;
    if (s_perf.fps > FPS_DISPLAY_MAX) {
        s_perf.fps = FPS_DISPLAY_MAX;
    }

    /* CPU: SDK profiler (float % → 整数) */
    {
        float cpu = cpu_get_usage();
        uint32_t pct = (uint32_t)(cpu + 0.5f);
        if (pct > 100U) pct = 100U;
        s_perf.cpu = pct;
    }
}

uint32_t app_ui_perf_get_fps(void)
{
    return s_perf.fps;
}

uint32_t app_ui_perf_get_cpu(void)
{
    return s_perf.cpu;
}

void app_ui_perf_show(lv_obj_t *fps_label, lv_obj_t *cpu_label)
{
    char buf[16];

    if (fps_label != NULL) {
        (void)snprintf(buf, sizeof(buf), "%u", (unsigned int)s_perf.fps);
        app_ui_optimize_label_set_text_if_changed(fps_label, buf);
    }
    if (cpu_label != NULL) {
        (void)snprintf(buf, sizeof(buf), "%u%%", (unsigned int)s_perf.cpu);
        app_ui_optimize_label_set_text_if_changed(cpu_label, buf);
    }
}
