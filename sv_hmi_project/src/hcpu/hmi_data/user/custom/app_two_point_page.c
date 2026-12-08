/**
 * @file app_two_point_page.c
 * @brief 双指针界面实现：车速算法（随机目标 + 指数逼近）+ 车速/里程文本
 *
 * 指针算法移植自 app_ui_main_page.c：
 *   随机目标(怠速 600~900 / 高转 2700~3000, 每 500ms 换) + 指数逼近
 *   (步进 = dt × 角度差 / 720, 帧率无关, 自然加减速) + 死区抑制重绘。
 *   指针与圆弧由同一角度 val 驱动, 严格同步。
 *
 * 本模块不创建控件: 控件由 page/two_point_page.c 创建并登记到 g_widgets_two_point_page。
 */
#include "app_two_point_page.h"
#include "app_ui_optimize_api.h"        /* UI 优化公共 API */
#include "app_main_page.h"              /* hmi_var_set_drive_data 声明 */
#include "../page/hmi_page_manager.h"   /* hmi_page_find_by_name */
#include "../var/hmi_widgets.h"         /* g_widgets_two_point_page */
#include "common_log.h"
#include "app_ui_perf.h"                /* FPS/CPU 计算模块 */
#include "app_menu_page.h"              /* app_menu_ui_loop: 菜单浮层刷新(仅菜单态) */
#include <stdio.h>
#include <stdlib.h>                     /* rand(): 指针随机目标 */

/* ============================================================
 * 表盘参数 (与 two_point_page.c 的 arc range 600~3000 一致)
 * ============================================================ */
#define DIAL_MIN              (500U)
#define DIAL_MAX              (3100U)
#define PTR_TARGET_MS         (500U)    /* 每 500ms 换一次随机目标 */
#define RUD_LO_MIN            (500U)    /* 随机目标低端(怠速) */
#define RUD_LO_MAX            (900U)
#define RUD_HI_MIN            (2700U)   /* 随机目标高端(高转) */
#define RUD_HI_MAX            (3100U)
#define RUD_HI_RATIO          (2U)      /* 1/2 概率落在高端 */
#define RUD_SCARE             (720.0f)  /* 指数逼近缩放除数: 步进=dt×差/该值 */
#define RUD_MAX_TICK          (30U)     /* 单帧时间上限(ms), 限制卡顿大跳 */
#define ANGLE_DEADZONE        (4U)      /* 死区(0.1°单位), 小于此值不重绘 */

#define DIAL_TICK_MS          (16U)     /* 指针刷新周期(ms) */
#define TEXT_TICK_MS          (100U)    /* 车速/里程文本刷新周期(ms) */

/* ============================================================
 * 模块状态 (结构体封装)
 * ============================================================ */
typedef struct {
    /* 表盘: 随机目标 + 指数逼近 */
    float    rud_cur;          /* 当前角度(0.1°单位) */
    float    rud_target;       /* 随机目标角度 */
    uint32_t rud_tick;         /* 上次逼近时刻, 0=未建立 */
    uint32_t rud_target_ms;    /* 上次换目标时刻, 0=未建立 */
    uint16_t dial_last_val;    /* 上次写入角度(差异检测) */

    /* 车速/里程 */
    sv_int32_t  speed_val;     /* 0~199 */
    sv_uint32_t total_odometer;
    sv_uint32_t trip_odometer;
    uint32_t    text_accum_ms;

    uint32_t pointer_accum_ms;
    uint32_t perf_accum_ms;    /* FPS/CPU 刷新累加器 (1s) */
    uint32_t loop_cnt;
    app_two_point_state_t state;
    uint8_t  inited;
} app_two_point_ctx_t;

static app_two_point_ctx_t s_two_point = {
    .state = APP_TWO_POINT_STATE_IDLE,
};

/* ============================================================
 * 内部工具
 * ============================================================ */

/** @brief uint16 绝对差, 用于死区判断 */
static uint16_t two_point_u16_diff(uint16_t a, uint16_t b)
{
    return (a > b) ? (uint16_t)(a - b) : (uint16_t)(b - a);
}

/** @brief 计算两个毫秒计数间隔(考虑 32 位回绕) */
static uint32_t two_point_tick_span(uint32_t new_tick, uint32_t old_tick)
{
    return (new_tick >= old_tick) ? (new_tick - old_tick)
                                  : (new_tick + 0xFFFFFFFFUL - old_tick);
}

/**
 * @brief 指针指数逼近: 当前角度按 dt×角度差/720 向目标平滑靠近
 * @note  距离越远步进越大(自然加速), 越近越小(自然减速); 帧率无关; 到位钳到目标防过冲。
 */
static float two_point_rud_approach(uint32_t now_ms)
{
    uint32_t span;
    float    scale;

    if (s_two_point.rud_tick == 0U) {
        s_two_point.rud_tick = now_ms;
        s_two_point.rud_cur  = s_two_point.rud_target;   /* 首帧直接落到目标 */
        return s_two_point.rud_cur;
    }

    span = two_point_tick_span(now_ms, s_two_point.rud_tick);
    s_two_point.rud_tick = now_ms;
    if (span > RUD_MAX_TICK) {
        span = RUD_MAX_TICK;
    }

    if (s_two_point.rud_cur > s_two_point.rud_target) {
        scale = (float)span * (s_two_point.rud_cur - s_two_point.rud_target) / RUD_SCARE;
        if (scale < s_two_point.rud_cur) {
            s_two_point.rud_cur -= scale;
            if (s_two_point.rud_cur < s_two_point.rud_target) {
                s_two_point.rud_cur = s_two_point.rud_target;
            }
        }
    } else if (s_two_point.rud_cur < s_two_point.rud_target) {
        scale = (float)span * (s_two_point.rud_target - s_two_point.rud_cur) / RUD_SCARE;
        if (scale != 0.0f) {
            s_two_point.rud_cur += scale;
            if (s_two_point.rud_cur > s_two_point.rud_target) {
                s_two_point.rud_cur = s_two_point.rud_target;
            }
        }
    }

    return s_two_point.rud_cur;
}

/** @brief 生成随机目标角度(只落低端或高端区间, 中间段不取) */
static uint16_t two_point_random_target(void)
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
 * @note  指针(ui_left_zh/ui_right_zh) 与 圆弧(ui_left_arc/ui_right_arc)
 *        由同一 val 驱动, 严格同步; 死区抑制无效重绘。
 */
static void two_point_dial_update(uint32_t now_ms)
{
    hmi_page_two_point_page_widgets_t *w = &g_widgets_two_point_page;
    lv_obj_t *ptr = w->ui_left_zh;
    uint32_t dt;
    float    cur;
    uint16_t val;

    if (ptr == NULL) {
        return;                                     /* 页面未加载 */
    }

    /* 随机目标: 每 PTR_TARGET_MS 换一次 */
    if (s_two_point.rud_target_ms == 0U) {
        s_two_point.rud_target_ms = (now_ms != 0U) ? now_ms : 1U;
        s_two_point.rud_target    = (float)DIAL_MIN;
    }
    dt = two_point_tick_span(now_ms, s_two_point.rud_target_ms);
    if (dt >= PTR_TARGET_MS) {
        s_two_point.rud_target_ms = now_ms;
        s_two_point.rud_target = (float)two_point_random_target();
    }

    /* 指数逼近 */
    cur = two_point_rud_approach(now_ms);
    val = (uint16_t)(cur + 0.5f);
    if (val < DIAL_MIN) {
        val = DIAL_MIN;
    } else if (val > DIAL_MAX) {
        val = DIAL_MAX;
    }

    /* 死区: 变化小于阈值不重绘 */
    if (two_point_u16_diff(val, s_two_point.dial_last_val) < ANGLE_DEADZONE) {
        return;
    }
    s_two_point.dial_last_val = val;

    /* 指针 + 圆弧: 同一 val, 一次更新, 严格同步 */
    if (w->ui_left_zh  != NULL) lv_img_set_angle(w->ui_left_zh,  (int16_t)val);
    if (w->ui_right_zh != NULL) lv_img_set_angle(w->ui_right_zh, (int16_t)val);
    if (w->ui_left_arc  != NULL) lv_arc_set_value(w->ui_left_arc,  (int32_t)val);
    if (w->ui_right_arc != NULL) lv_arc_set_value(w->ui_right_arc, (int32_t)val);
}

/**
 * @brief 100ms 车速/里程文本刷新
 * @note  车速由当前表盘角度 val 线性映射到 0~199 (600→0, 3000→199)
 */
static void two_point_task_100ms_text(void)
{
    hmi_page_two_point_page_widgets_t *w = &g_widgets_two_point_page;
    char buf[8];

    /* 表盘角度(600~3000) → 车速(0~199) */
    {
        float ratio = (s_two_point.rud_cur - (float)DIAL_MIN) /
                      (float)(DIAL_MAX - DIAL_MIN);
        if (ratio < 0.0f) ratio = 0.0f;
        if (ratio > 1.0f) ratio = 1.0f;
        s_two_point.speed_val = (sv_int32_t)(ratio * 199.0f + 0.5f);
    }

    /* 三个车速标签 */
    (void)snprintf(buf, sizeof(buf), "%d", (int)s_two_point.speed_val);
    if (w->ui_label_9       != NULL) app_ui_optimize_label_set_text_if_changed(w->ui_label_9, buf);
    if (w->ui_label_9_copy1 != NULL) app_ui_optimize_label_set_text_if_changed(w->ui_label_9_copy1, buf);
    if (w->ui_label_10      != NULL) app_ui_optimize_label_set_text_if_changed(w->ui_label_10, buf);

    /* 里程累计 (0~599 / 0~999999) */
    s_two_point.trip_odometer += (sv_uint32_t)s_two_point.speed_val;
    if (s_two_point.trip_odometer >= 59900U) s_two_point.trip_odometer = 0U;
    (void)snprintf(buf, sizeof(buf), "%u", (unsigned int)(s_two_point.trip_odometer / 100U));
    if (w->ui_trap_a_text != NULL) app_ui_optimize_label_set_text_if_changed(w->ui_trap_a_text, buf);

    s_two_point.total_odometer += (sv_uint32_t)s_two_point.speed_val;
    if (s_two_point.total_odometer >= 99999900U) s_two_point.total_odometer = 0U;
    (void)snprintf(buf, sizeof(buf), "%u", (unsigned int)(s_two_point.total_odometer / 100U));
    if (w->ui_odo_text != NULL) app_ui_optimize_label_set_text_if_changed(w->ui_odo_text, buf);

    /* 同步数据层 */
    hmi_var_set_drive_data(s_two_point.speed_val, s_two_point.trip_odometer,
                           s_two_point.total_odometer, 0U);
}

/**
 * @brief FPS/CPU 显示刷新 (每秒)
 * @note  计算由 app_ui_perf 模块负责, 本函数只取值显示
 */
static void two_point_task_perf(void)
{
    hmi_page_two_point_page_widgets_t *w = &g_widgets_two_point_page;

    /* 显示交给 perf 模块的 show 辅助, 传入本界面的控件句柄 */
    app_ui_perf_show(w->ui_two_point_fps_text, w->ui_two_point_cpu_text);
}

/* ============================================================
 * 对外接口
 * ============================================================ */
void app_two_point_init(void)
{
    if (s_two_point.inited != 0U) return;
    s_two_point.inited = 1U;
    s_two_point.state  = APP_TWO_POINT_STATE_IDLE;
    s_two_point.rud_cur       = (float)DIAL_MIN;
    s_two_point.rud_target    = (float)DIAL_MIN;
    s_two_point.rud_tick      = 0U;
    s_two_point.rud_target_ms = 0U;
    s_two_point.dial_last_val = 0xFFFFU;   /* 首帧强制刷新 */
    s_two_point.text_accum_ms = 0U;
    s_two_point.pointer_accum_ms = 0U;
    s_two_point.perf_accum_ms = 0U;
}

void app_two_point_loop(uint32_t delta_ms)
{
    uint32_t now_ms;

    if (s_two_point.inited == 0U) return;
    if (s_two_point.state != APP_TWO_POINT_STATE_RUNNING) return;

    s_two_point.loop_cnt++;
    now_ms = lv_tick_get();

    /* 菜单浮层刷新: 仅双指针界面 + 菜单打开(sub!=NONE)时执行, 内部有门控 */
    app_menu_ui_loop();

    /* 表盘: 每 DIAL_TICK_MS(16ms) 一次 */
    s_two_point.pointer_accum_ms += delta_ms;
    if (s_two_point.pointer_accum_ms >= DIAL_TICK_MS) {
        s_two_point.pointer_accum_ms %= DIAL_TICK_MS;
        two_point_dial_update(now_ms);
    }

    /* 车速/里程文本: 每 TEXT_TICK_MS(100ms) 一次 */
    s_two_point.text_accum_ms += delta_ms;
    if (s_two_point.text_accum_ms >= TEXT_TICK_MS) {
        s_two_point.text_accum_ms %= TEXT_TICK_MS;
        two_point_task_100ms_text();
    }

    /* FPS/CPU: 每 1000ms 一次 */
    s_two_point.perf_accum_ms += delta_ms;
    if (s_two_point.perf_accum_ms >= 1000U) {
        s_two_point.perf_accum_ms %= 1000U;
        two_point_task_perf();
    }
}

void app_two_point_enter(void)
{
    s_two_point.state = APP_TWO_POINT_STATE_RUNNING;

    /* 表盘状态复位: 每次进入从最低点重新开始 */
    s_two_point.rud_cur       = (float)DIAL_MIN;
    s_two_point.rud_target    = (float)DIAL_MIN;
    s_two_point.rud_tick      = 0U;
    s_two_point.rud_target_ms = 0U;
    s_two_point.dial_last_val = 0xFFFFU;
    s_two_point.pointer_accum_ms = 0U;
    s_two_point.text_accum_ms    = 0U;
    s_two_point.perf_accum_ms    = 0U;
    s_two_point.loop_cnt = 0U;

    /* 切到双指针界面 */
    int page_idx = hmi_page_find_by_name("two_point_page");
    if (page_idx >= 0) {
        hmi_page_navigate_to_anim(page_idx, LV_SCR_LOAD_ANIM_NONE, 0, 0, false, true);
        SV_LOG_INFO("[TWO_POINT] enter: page_idx=%d", page_idx);
    } else {
        SV_LOG_INFO("[TWO_POINT] enter: page not found!");
    }
}

void app_two_point_exit(void)
{
    /* 退出界面: state 置非 RUNNING 后 loop 不再刷新 */
    s_two_point.state = APP_TWO_POINT_STATE_SUSPENDED;
}

app_two_point_state_t app_two_point_get_state(void)
{
    return s_two_point.state;
}
