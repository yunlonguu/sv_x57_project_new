/**
 * @file app_one_point_page.c
 * @brief 单指针界面实现：车速算法（随机目标 + 指数逼近）
 *
 * 算法与 app_two_point_page.c 一致, 移植自 app_ui_main_page.c:
 *   随机目标(怠速 600~900 / 高转 2700~3000, 每 500ms 换) + 指数逼近
 *   (步进 = dt × 角度差 / 720, 帧率无关, 自然加减速) + 死区抑制重绘。
 *   指针(ui_image_39) 与 圆弧(ui_arc_3) 由同一 val 驱动, 严格同步 600~3000。
 *
 * 本模块不创建控件: 控件由 page/one_point_page.c 创建。
 */
#include "app_one_point_page.h"
#include "../page/hmi_page_manager.h"   /* hmi_page_find_by_name / hmi_page_navigate_to_anim */
#include "../var/hmi_widgets.h"         /* g_widgets_one_point_page */
#include "app_ui_perf.h"                /* FPS/CPU 显示 */
#include "common_log.h"
#include <stdlib.h>                     /* rand(): 随机目标 */

/* ============================================================
 * 表盘参数 (与 one_point_page.c 的 arc range 600~3000 一致)
 * ============================================================ */
#define DIAL_MIN              (600U)
#define DIAL_MAX              (3000U)
#define PTR_TARGET_MS         (500U)    /* 每 500ms 换一次随机目标 */
#define RUD_LO_MIN            (600U)
#define RUD_LO_MAX            (900U)
#define RUD_HI_MIN            (2700U)
#define RUD_HI_MAX            (3000U)
#define RUD_HI_RATIO          (2U)      /* 1/2 概率高转 */
#define RUD_SCARE             (720.0f)  /* 步进 = dt×差/该值 */
#define RUD_MAX_TICK          (30U)     /* 单帧 dt 上限 */
#define ANGLE_DEADZONE        (4U)      /* 死区(0.1°) */
#define DIAL_TICK_MS          (16U)     /* 指针刷新周期 */

typedef struct {
    /* 表盘 */
    float    rud_cur;
    float    rud_target;
    uint32_t rud_tick;
    uint32_t rud_target_ms;
    uint16_t dial_last_val;
    uint32_t pointer_accum_ms;

    uint32_t tick_ms;
    uint32_t loop_cnt;
    app_one_point_state_t state;
    uint8_t  inited;
} app_one_point_ctx_t;

static app_one_point_ctx_t s_one_point = {
    .state = APP_ONE_POINT_STATE_IDLE,
};

/* ============================================================
 * 内部工具
 * ============================================================ */
static uint16_t one_point_u16_diff(uint16_t a, uint16_t b)
{
    return (a > b) ? (uint16_t)(a - b) : (uint16_t)(b - a);
}

static uint32_t one_point_tick_span(uint32_t new_tick, uint32_t old_tick)
{
    return (new_tick >= old_tick) ? (new_tick - old_tick)
                                  : (new_tick + 0xFFFFFFFFUL - old_tick);
}

/** @brief 指数逼近: 当前角度按 dt×角度差/720 靠近目标 */
static float one_point_rud_approach(uint32_t now_ms)
{
    uint32_t span;
    float    scale;

    if (s_one_point.rud_tick == 0U) {
        s_one_point.rud_tick = now_ms;
        s_one_point.rud_cur  = s_one_point.rud_target;
        return s_one_point.rud_cur;
    }

    span = one_point_tick_span(now_ms, s_one_point.rud_tick);
    s_one_point.rud_tick = now_ms;
    if (span > RUD_MAX_TICK) {
        span = RUD_MAX_TICK;
    }

    if (s_one_point.rud_cur > s_one_point.rud_target) {
        scale = (float)span * (s_one_point.rud_cur - s_one_point.rud_target) / RUD_SCARE;
        if (scale < s_one_point.rud_cur) {
            s_one_point.rud_cur -= scale;
            if (s_one_point.rud_cur < s_one_point.rud_target) {
                s_one_point.rud_cur = s_one_point.rud_target;
            }
        }
    } else if (s_one_point.rud_cur < s_one_point.rud_target) {
        scale = (float)span * (s_one_point.rud_target - s_one_point.rud_cur) / RUD_SCARE;
        if (scale != 0.0f) {
            s_one_point.rud_cur += scale;
            if (s_one_point.rud_cur > s_one_point.rud_target) {
                s_one_point.rud_cur = s_one_point.rud_target;
            }
        }
    }
    return s_one_point.rud_cur;
}

/** @brief 随机目标: 低端(怠速) 或 高端(高转) */
static uint16_t one_point_random_target(void)
{
    uint16_t lo;
    uint16_t hi;

    if ((RUD_HI_RATIO > 0U) && ((rand() % RUD_HI_RATIO) == 0U)) {
        hi = (uint16_t)(RUD_HI_MAX - RUD_HI_MIN + 1U);
        return (uint16_t)(RUD_HI_MIN + (rand() % hi));
    }
    lo = (uint16_t)(RUD_LO_MAX - RUD_LO_MIN + 1U);
    return (uint16_t)(RUD_LO_MIN + (rand() % lo));
}

/**
 * @brief 表盘更新: 随机目标 + 指数逼近, 输出指针/圆弧
 * @note  指针 ui_image_39 (BIN 可旋转) 与 圆弧 ui_arc_3 由同一 val 驱动
 */
static void one_point_dial_update(uint32_t now_ms)
{
    hmi_page_one_point_page_widgets_t *w = &g_widgets_one_point_page;
    lv_obj_t *ptr = w->ui_image_39;
    uint32_t dt;
    float    cur;
    uint16_t val;

    if (ptr == NULL) {
        return;                                     /* 页面未加载 */
    }

    /* 随机目标: 每 PTR_TARGET_MS 换一次 */
    if (s_one_point.rud_target_ms == 0U) {
        s_one_point.rud_target_ms = (now_ms != 0U) ? now_ms : 1U;
        s_one_point.rud_target    = (float)DIAL_MIN;
    }
    dt = one_point_tick_span(now_ms, s_one_point.rud_target_ms);
    if (dt >= PTR_TARGET_MS) {
        s_one_point.rud_target_ms = now_ms;
        s_one_point.rud_target = (float)one_point_random_target();
    }

    /* 指数逼近 */
    cur = one_point_rud_approach(now_ms);
    val = (uint16_t)(cur + 0.5f);
    if (val < DIAL_MIN) {
        val = DIAL_MIN;
    } else if (val > DIAL_MAX) {
        val = DIAL_MAX;
    }

    /* 死区: 变化小于阈值不重绘 */
    if (one_point_u16_diff(val, s_one_point.dial_last_val) < ANGLE_DEADZONE) {
        return;
    }
    s_one_point.dial_last_val = val;

    /* 指针 + 圆弧: 同一 val, 严格同步 */
    if (w->ui_image_39 != NULL) lv_img_set_angle(w->ui_image_39, (int16_t)val);
    if (w->ui_arc_3    != NULL) lv_arc_set_value(w->ui_arc_3, (int32_t)val);
}

/* ============================================================
 * 对外接口
 * ============================================================ */
void app_one_point_init(void)
{
    if (s_one_point.inited != 0U) return;
    s_one_point.inited = 1U;
    s_one_point.state  = APP_ONE_POINT_STATE_IDLE;
    s_one_point.rud_cur       = (float)DIAL_MIN;
    s_one_point.rud_target    = (float)DIAL_MIN;
    s_one_point.rud_tick      = 0U;
    s_one_point.rud_target_ms = 0U;
    s_one_point.dial_last_val = 0xFFFFU;
    s_one_point.pointer_accum_ms = 0U;
}

void app_one_point_loop(uint32_t delta_ms)
{
    if (s_one_point.inited == 0U) return;
    if (s_one_point.state != APP_ONE_POINT_STATE_RUNNING) return;

    s_one_point.tick_ms += delta_ms;
    s_one_point.loop_cnt++;

    /* 表盘: 每 DIAL_TICK_MS(16ms) 一次 */
    s_one_point.pointer_accum_ms += delta_ms;
    if (s_one_point.pointer_accum_ms >= DIAL_TICK_MS) {
        s_one_point.pointer_accum_ms %= DIAL_TICK_MS;
        one_point_dial_update(lv_tick_get());
    }

    /* FPS/CPU 显示: 每秒一次 */
    if (s_one_point.tick_ms >= 1000U) {
        s_one_point.tick_ms %= 1000U;
        hmi_page_one_point_page_widgets_t *w = &g_widgets_one_point_page;
        app_ui_perf_show(w->ui_one_point_fps_text, w->ui_one_point_cpu_text);
    }
}

void app_one_point_enter(void)
{
    s_one_point.state   = APP_ONE_POINT_STATE_RUNNING;
    s_one_point.tick_ms = 0U;

    /* 表盘状态复位: 每次进入从最低点重新开始 */
    s_one_point.rud_cur       = (float)DIAL_MIN;
    s_one_point.rud_target    = (float)DIAL_MIN;
    s_one_point.rud_tick      = 0U;
    s_one_point.rud_target_ms = 0U;
    s_one_point.dial_last_val = 0xFFFFU;
    s_one_point.pointer_accum_ms = 0U;

    /* 切到单指针界面 */
    int page_idx = hmi_page_find_by_name("one_point_page");
    if (page_idx >= 0) {
        hmi_page_navigate_to_anim(page_idx, LV_SCR_LOAD_ANIM_NONE, 0, 0, false, true);
        SV_LOG_INFO("[ONE_POINT] enter: page_idx=%d", page_idx);
    } else {
        SV_LOG_INFO("[ONE_POINT] enter: page not found!");
    }
}

void app_one_point_exit(void)
{
    s_one_point.state = APP_ONE_POINT_STATE_SUSPENDED;
}

app_one_point_state_t app_one_point_get_state(void)
{
    return s_one_point.state;
}
