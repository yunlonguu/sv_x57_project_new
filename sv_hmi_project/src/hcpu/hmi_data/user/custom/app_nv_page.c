/**
 * @file app_nv_page.c
 * @brief 投屏显示调度层实现 (NV = Navigate/cast Video Module)
 *
 * 职责: 对外只提供 init/loop; loop 内按 WiFi/BLE 通道分发显示轮询,
 *       并返回"是否处于投屏中"供 app_main_page 门控主界面刷新。
 *
 * 调用位置: custom.c 的 custom_loop() 状态机 NV 态 (LVGL 线程, 每拍调用)。
 * 分层: App(hmi/custom) → App(sv_app), 单向依赖。
 */
#include "app_nv_page.h"
#include "app_wifi_nv.h"
#include "app_bt.h"                     /* app_bt_get_lyrics: 最新音乐信息/歌词 */
#include "app_ble_nv.h"
#include "app_ui_perf.h"                /* FPS/CPU 显示 */
#include "../var/hmi_widgets.h"         /* g_widgets_nv_page */
#include "../var/hmi_resource.h"        /* ui_nv_img 全局句柄(不受 widgets clear 影响) */
#include "../page/hmi_page_manager.h"   /* hmi_page_find_by_name / navigate_to_anim */
#include "common_log.h"
#include "app_ui_optimize_api.h"        /* app_ui_optimize_label_set_text_if_changed */
#include <stdio.h>                      /* snprintf */
#include <stdlib.h>                     /* rand(): 车速随机目标 */
#include <string.h>                     /* strcmp: 歌词变化检测 */

/* 模块状态: 所有变量集中到结构体 */
typedef struct {
    sv_uint8_t inited;
    sv_uint8_t entered;
    uint32_t   tick_ms;
    uint32_t   perf_last_ms;   /* FPS/CPU 显示上次时刻 */

    /* 车速文本 (同 app_two_point_page.c: 随机目标 + 指数逼近) */
    float      speed_rud_cur;       /* 当前角度(0.1°单位), 双指针同源 val */
    float      speed_rud_target;    /* 随机目标角度 */
    uint32_t   speed_rud_tick;      /* 上次逼近时刻, 0=未建立 */
    uint32_t   speed_dial_last_ms;  /* 16ms 逼近节拍 */
    uint32_t   speed_target_ms;     /* 500ms 换随机目标 */
    uint32_t   speed_last_ms;       /* 100ms 文本刷新 */
    sv_int32_t speed_val;           /* 当前车速 0~199 */
    int16_t    speed_last_val;      /* 上次已显示车速 (-1=强制首帧刷新) */

    /* image_33 灯闪烁 (250ms 亮 / 250ms 灭) */
    uint32_t   blink_last_ms;
    uint8_t    blink_on;

    /* image_34 灯闪烁 (500ms 亮 / 500ms 灭) */
    uint32_t   blink34_last_ms;
    uint8_t    blink34_on;

    /* label_11 歌词显示 (100ms 变化检测) */
    uint32_t   lyrics_last_ms;
} app_nv_ctx_t;

static app_nv_ctx_t s_nv = {0};

/* ============================================================
 * 车速文本参数 (同 app_two_point_page.c 的车速算法)
 * ============================================================ */
#define NV_DIAL_TICK_MS     (16U)     /* 角度逼近周期, 同双指针页 DIAL_TICK_MS */
#define NV_SPEED_TEXT_MS    (100U)    /* 车速文本刷新周期 */
#define NV_SPEED_MAX        (199)

#define NV_DIAL_MIN         (500U)
#define NV_DIAL_MAX         (3100U)
#define NV_SPEED_TARGET_MS  (500U)    /* 每 500ms 换一次随机目标 */
#define NV_SPEED_LO_MIN     (500U)
#define NV_SPEED_LO_MAX     (900U)
#define NV_SPEED_HI_MIN     (2700U)
#define NV_SPEED_HI_MAX     (3100U)
#define NV_SPEED_HI_RATIO   (2U)      /* 1/2 概率落在高端 */
#define NV_SPEED_SCARE      (720.0f)  /* 指数逼近除数: step = dt * diff / scare */
#define NV_SPEED_MAX_TICK   (30U)     /* 单帧时间上限, 防止卡顿大跳 */

/* ============================================================
 * image_33/image_34 灯闪烁参数
 * ============================================================ */
#define NV_BLINK_MS         (250U)    /* image_33: 亮/灭各 250ms */
#define NV_BLINK34_MS       (500U)    /* image_34: 亮/灭各 500ms */
#define NV_LYRICS_TICK_MS   (100U)    /* label_11 歌词检查周期 */

void app_nv_init(void)
{
    if (s_nv.inited != 0U) return;
    s_nv.inited = 1U;
}

void app_nv_enter(void)
{
    s_nv.entered = 1U;
    s_nv.tick_ms = 0U;
    s_nv.perf_last_ms = 0U;
    s_nv.speed_rud_cur = (float)NV_DIAL_MIN;
    s_nv.speed_rud_target = (float)NV_DIAL_MIN;
    s_nv.speed_rud_tick = 0U;
    s_nv.speed_dial_last_ms = 0U;
    s_nv.speed_target_ms = 0U;
    s_nv.speed_last_ms = 0U;
    s_nv.speed_val = 0U;
    s_nv.speed_last_val = -1;    /* 强制首帧刷新车速 */
    s_nv.blink_last_ms  = 0U;
    s_nv.blink_on       = 0U;
    s_nv.blink34_last_ms = 0U;
    s_nv.blink34_on      = 0U;
    s_nv.lyrics_last_ms  = 0U;

    /* 切到导航界面 (长按上键循环切换需要, 否则状态变了屏幕不变) */
    int page_idx = hmi_page_find_by_name("nv_page");
    if (page_idx >= 0) {
        hmi_page_navigate_to_anim(page_idx, LV_SCR_LOAD_ANIM_NONE, 0, 0, false, true);
        SV_LOG_INFO("[NV] enter: page_idx=%d", page_idx);
    } else {
        SV_LOG_INFO("[NV] enter: page not found!");
    }

    /* 把 NV 页的 nv_img 交给投屏模块作为显示目标 (container_2 下)
       用全局 ui_nv_img: nv_page_create 时赋值, 不受 g_widgets clear 影响 */
    SV_LOG_INFO("[NV] set cast img: ui_nv_img=%p", (void *)ui_nv_img);
    app_wifi_nv_set_img(ui_nv_img);
}

void app_nv_exit(void)
{
    s_nv.entered = 0U;
    /* 归还显示目标: 恢复投屏模块自建全屏 img (NV 页将被切页销毁) */
    app_wifi_nv_set_img(SV_NULL);
}

/**
 * @brief WiFi 通道轮询 (内部函数)
 * @return SV_TRUE: WiFi 投屏画面在显示
 */
static sv_uint8_t app_nv_wifi_loop(void)
{
    (void)app_wifi_nv_display_update();
    return app_wifi_nv_is_active();
}

/**
 * @brief BLE 通道轮询 (内部函数)
 * @return SV_TRUE: BLE 投屏画面在显示
 * @note 当前 BLE 未启用 (SV_MODULE_BT_ENABLE=0), app_ble_nv 模块空转;
 *       BLE 激活态待其提供 is_active 接口后接入, 现在恒返回 SV_FALSE。
 */
static sv_uint8_t app_nv_ble_loop(void)
{
    (void)app_ble_nv_display_update();
    return SV_FALSE;                    /* 待接入: app_ble_nv_is_active() */
}

/** @brief uint32 毫秒计数间隔 (考虑 32 位回绕) */
static uint32_t app_nv_tick_span(uint32_t new_tick, uint32_t old_tick)
{
    return (new_tick >= old_tick) ? (new_tick - old_tick)
                                  : (new_tick + 0xFFFFFFFFUL - old_tick);
}

/** @brief 车速随机目标: 只落低端怠速或高端区间 */
static uint16_t app_nv_speed_random_target(void)
{
    uint16_t range;

    if ((NV_SPEED_HI_RATIO > 0U) && ((rand() % NV_SPEED_HI_RATIO) == 0U)) {
        range = (uint16_t)(NV_SPEED_HI_MAX - NV_SPEED_HI_MIN + 1U);
        return (uint16_t)(NV_SPEED_HI_MIN + (rand() % range));
    }

    range = (uint16_t)(NV_SPEED_LO_MAX - NV_SPEED_LO_MIN + 1U);
    return (uint16_t)(NV_SPEED_LO_MIN + (rand() % range));
}

/** @brief 指数逼近: 当前角度按 dt × 角度差 / 720 向目标平滑靠近 */
static float app_nv_speed_approach(uint32_t now_ms)
{
    uint32_t span;
    float scale;

    if (s_nv.speed_rud_tick == 0U) {
        s_nv.speed_rud_tick = now_ms;
        s_nv.speed_rud_cur  = s_nv.speed_rud_target;
        return s_nv.speed_rud_cur;
    }

    span = app_nv_tick_span(now_ms, s_nv.speed_rud_tick);
    s_nv.speed_rud_tick = now_ms;
    if (span > NV_SPEED_MAX_TICK) {
        span = NV_SPEED_MAX_TICK;
    }

    if (s_nv.speed_rud_cur > s_nv.speed_rud_target) {
        scale = (float)span * (s_nv.speed_rud_cur - s_nv.speed_rud_target) / NV_SPEED_SCARE;
        if (scale < s_nv.speed_rud_cur) {
            s_nv.speed_rud_cur -= scale;
            if (s_nv.speed_rud_cur < s_nv.speed_rud_target) {
                s_nv.speed_rud_cur = s_nv.speed_rud_target;
            }
        }
    } else if (s_nv.speed_rud_cur < s_nv.speed_rud_target) {
        scale = (float)span * (s_nv.speed_rud_target - s_nv.speed_rud_cur) / NV_SPEED_SCARE;
        if (scale != 0.0f) {
            s_nv.speed_rud_cur += scale;
            if (s_nv.speed_rud_cur > s_nv.speed_rud_target) {
                s_nv.speed_rud_cur = s_nv.speed_rud_target;
            }
        }
    }

    return s_nv.speed_rud_cur;
}

/**
 * @brief 角度驱动刷新 (同 app_two_point_page.c:two_point_dial_update)
 * @note  每 16ms 更新随机目标 + 指数逼近; NV 页没有指针/圆弧控件,
 *        因此只维护隐藏角度 s_nv.speed_rud_cur, 供车速文本同源取值。
 */
static void app_nv_speed_dial_update(uint32_t now_ms)
{
    uint32_t dt;

    if (s_nv.speed_dial_last_ms == 0U) {
        s_nv.speed_dial_last_ms = now_ms;
        return;
    }
    if (app_nv_tick_span(now_ms, s_nv.speed_dial_last_ms) < NV_DIAL_TICK_MS) {
        return;
    }
    s_nv.speed_dial_last_ms = now_ms;

    /* 随机目标: 每 500ms 换一次 */
    if (s_nv.speed_target_ms == 0U) {
        s_nv.speed_target_ms = (now_ms != 0U) ? now_ms : 1U;
        s_nv.speed_rud_target = (float)NV_DIAL_MIN;
    }
    dt = app_nv_tick_span(now_ms, s_nv.speed_target_ms);
    if (dt >= NV_SPEED_TARGET_MS) {
        s_nv.speed_target_ms = now_ms;
        s_nv.speed_rud_target = (float)app_nv_speed_random_target();
    }

    (void)app_nv_speed_approach(now_ms);
}

/**
 * @brief 100ms 车速文本刷新 (同 app_two_point_page.c:two_point_task_100ms_text)
 * @note  车速来自当前隐藏角度 s_nv.speed_rud_cur 的线性映射: 500~3100 → 0~199。
 */
static void app_nv_speed_text_update(uint32_t now_ms)
{
    hmi_page_nv_page_widgets_t *w = &g_widgets_nv_page;
    char buf[8];
    float ratio;
    float cur;

    if (app_nv_tick_span(now_ms, s_nv.speed_last_ms) < NV_SPEED_TEXT_MS) {
        return;                          /* 100ms 文本节流 */
    }
    s_nv.speed_last_ms = now_ms;

    cur = s_nv.speed_rud_cur;
    if (cur < (float)NV_DIAL_MIN) {
        cur = (float)NV_DIAL_MIN;
    } else if (cur > (float)NV_DIAL_MAX) {
        cur = (float)NV_DIAL_MAX;
    }

    ratio = (cur - (float)NV_DIAL_MIN) / (float)(NV_DIAL_MAX - NV_DIAL_MIN);
    if (ratio < 0.0f) ratio = 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;

    s_nv.speed_val = (sv_int32_t)(ratio * (float)NV_SPEED_MAX + 0.5f);
    if (s_nv.speed_val < 0) s_nv.speed_val = 0;
    if (s_nv.speed_val > NV_SPEED_MAX) s_nv.speed_val = NV_SPEED_MAX;

    /* 文本变化才刷新, 避免无效 label 重绘 */
    if (s_nv.speed_val == (sv_int32_t)s_nv.speed_last_val) {
        return;
    }
    s_nv.speed_last_val = (int16_t)s_nv.speed_val;

    (void)snprintf(buf, sizeof(buf), "%d", (int)s_nv.speed_val);
    app_ui_optimize_label_set_text_if_changed(w->ui_label_12, buf);
}

/** @brief 设置灯控件显示状态: 与当前 HIDDEN 状态一致时不操作 */
static void app_nv_led_set_visible(lv_obj_t *obj, uint8_t on)
{
    if (obj == NULL) {
        return;
    }

    if (on != 0U) {
        if (lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN) != 0U) {
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_HIDDEN);
        }
    } else {
        if (lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN) == 0U) {
            lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

/**
 * @brief image_33 灯闪烁 (同 app_two_point_page.c:turn_signal)
 * @note  last_ms + 周期到点翻转 on/off; 只有显示状态真的不同才 set flag。
 */
static void app_nv_led_blink_update(uint32_t now_ms)
{
    hmi_page_nv_page_widgets_t *w = &g_widgets_nv_page;

    if (s_nv.blink_last_ms == 0U) {
        s_nv.blink_last_ms = (now_ms != 0U) ? now_ms : 1U;
        s_nv.blink_on = 0U;
    }
    if (app_nv_tick_span(now_ms, s_nv.blink_last_ms) < NV_BLINK_MS) {
        return;
    }
    s_nv.blink_last_ms = now_ms;
    s_nv.blink_on = (s_nv.blink_on != 0U) ? 0U : 1U;

    app_nv_led_set_visible(w->ui_image_33, s_nv.blink_on);
}

/**
 * @brief image_34 灯闪烁 (同 image_33, 500ms 亮 / 500ms 灭)
 */
static void app_nv_img34_blink_update(uint32_t now_ms)
{
    hmi_page_nv_page_widgets_t *w = &g_widgets_nv_page;

    if (s_nv.blink34_last_ms == 0U) {
        s_nv.blink34_last_ms = (now_ms != 0U) ? now_ms : 1U;
        s_nv.blink34_on = 0U;
    }
    if (app_nv_tick_span(now_ms, s_nv.blink34_last_ms) < NV_BLINK34_MS) {
        return;
    }
    s_nv.blink34_last_ms = now_ms;
    s_nv.blink34_on = (s_nv.blink34_on != 0U) ? 0U : 1U;

    app_nv_led_set_visible(w->ui_image_34, s_nv.blink34_on);
}

/**
 * @brief label_11 歌词显示: 读取 app_bt 最新音乐信息 (独立模块)
 * @note  歌名 song_name 作为歌词栏显示; 内容不变不重绘
 */
static void app_nv_lyrics_text_update(uint32_t now_ms)
{
    hmi_page_nv_page_widgets_t *w = &g_widgets_nv_page;
    const sv_bt_event_lyrics_t *lyrics;
    const char *text;

    if (s_nv.lyrics_last_ms == 0U) {
        s_nv.lyrics_last_ms = (now_ms != 0U) ? now_ms : 1U;
    }
    if ((now_ms - s_nv.lyrics_last_ms) < NV_LYRICS_TICK_MS) {
        return;
    }
    s_nv.lyrics_last_ms = now_ms;

    lyrics = app_bt_get_lyrics();
    text = (lyrics != SV_NULL && lyrics->song_len > 0U)
           ? (const char *)lyrics->song_name
           : "";

    if (w->ui_label_11 == NULL) return;
    {
        const char *cur = lv_label_get_text(w->ui_label_11);
        if ((cur == NULL) || (strcmp(cur, text) != 0)) {
            lv_label_set_text(w->ui_label_11, text);
        }
    }
}

/**
 * @brief FPS/CPU 显示刷新 (每秒一次)
 * @note  计算由 app_ui_perf 模块负责, 本函数只负责本页控件显示
 */
static void app_nv_perf_show_update(uint32_t now_ms)
{
    if ((now_ms - s_nv.perf_last_ms) < 1000U) {
        return;                          /* 1s 节流 */
    }
    s_nv.perf_last_ms = now_ms;

    app_ui_perf_show(g_widgets_nv_page.ui_nv_fps_text,
                     g_widgets_nv_page.ui_nv_cpu_text);
}

sv_uint8_t app_nv_loop(void)
{
    s_nv.tick_ms++;
    if (s_nv.inited == 0U) {
        return SV_FALSE;
    }
    /* [自愈] 投屏收起(hide)后显示目标被清空, 再次投屏帧到来前需重新绑定 nv_img:
       否则 img_ensure 因无目标返回 FALSE, 所有帧被 drop → 无画面。
       长按上键切走再切回能恢复, 正是因为 enter 里重新 set_img; 这里每拍兜底。 */
    if ((app_wifi_nv_has_target() == SV_FALSE) && (ui_nv_img != NULL)) {
        SV_LOG_INFO("[NV] rebind cast img (was cleared by hide)");
        app_wifi_nv_set_img(ui_nv_img);
    }

    /* 两通道都轮询: 执行上屏 (返回值不用于判态, 判态统一用 app_nv_is_active) */
    (void)app_nv_wifi_loop();
    (void)app_nv_ble_loop();

    {
        uint32_t now = (uint32_t)lv_tick_get();

        /* 各显示模块独立节流 + 状态变化检测:
           - 角度逼近 16ms
           - FPS/CPU 1s
           - 车速文本 100ms
           - image_33 250ms 亮/灭, image_34 500ms 亮/灭
           - 歌词 100ms (暂保持关闭) */
        app_nv_speed_dial_update(now);
        app_nv_perf_show_update(now);
        app_nv_speed_text_update(now);
        app_nv_led_blink_update(now);
        app_nv_img34_blink_update(now);
        app_nv_lyrics_text_update(now);
    }


    /* 判态与进态用同一来源 (画面在显示), 仅连接不算投屏 */
    return app_nv_is_active();
}

sv_uint8_t app_nv_is_active(void)
{
    if (s_nv.inited == 0U) {
        return SV_FALSE;
    }
    /* WiFi: 必须有投屏画面在显示 (has_frame=1) 才算投屏态;
       仅 TCP 连接但首帧未上屏时不算, 此时主界面照常刷新。 */
    if (app_wifi_nv_is_active() != SV_FALSE) {
        return SV_TRUE;
    }
    /* BLE 通道待接入: 后续改为 app_ble_nv_is_active() */
    return SV_FALSE;
}
