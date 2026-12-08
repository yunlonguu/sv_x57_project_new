/**
 * @file app_key_ui.c
 * @brief 按键 → HMI 桥接实现（状态机式分发）
 *
 * 分层：
 *   App 线程(app_key_task) → app_key_ui_cb()  事件入环形队列, 不碰 LVGL
 *   LVGL 线程(custom_loop) → app_key_ui_process() 状态机分发到各 handler
 *
 * 功能：
 *   长按 SK_UP → 按固定顺序循环切换界面:
 *     双指针 → 单指针 → 导航 → 升级 → 二维码 → 双指针 ...
 */
#include "app_key_ui.h"
#include "custom.h"                     /* custom_set_page / custom_get_page */
#include "../../../sv_app/app_key.h"    /* app_key_set_callback / app_key_id_t */
#include "common_log.h"

/* ============================================================
 * 事件队列 (App 线程写尾, LVGL 线程读头, 单生产者单消费者)
 * ============================================================ */
#define KEY_UI_QUEUE_SIZE   8U

typedef struct {
    app_key_id_t  id;
    app_key_evt_t evt;
} key_ui_event_t;

static volatile key_ui_event_t s_queue[KEY_UI_QUEUE_SIZE];
static volatile uint8_t        s_q_head = 0U;
static volatile uint8_t        s_q_tail = 0U;

static void key_ui_enqueue(app_key_id_t id, app_key_evt_t evt)
{
    uint8_t next = (uint8_t)((s_q_tail + 1U) % KEY_UI_QUEUE_SIZE);

    if (next == s_q_head) {
        return;                          /* 队列满, 丢弃(不阻塞 App 线程) */
    }
    s_queue[s_q_tail].id  = id;
    s_queue[s_q_tail].evt = evt;
    s_q_tail = next;
}

static uint8_t key_ui_dequeue(key_ui_event_t *out)
{
    if (s_q_head == s_q_tail) {
        return 0U;                       /* 空 */
    }
    *out = s_queue[s_q_head];
    s_q_head = (uint8_t)((s_q_head + 1U) % KEY_UI_QUEUE_SIZE);
    return 1U;
}

/* ============================================================
 * 动作 handler (按按键模块区分)
 *   界面轮询逻辑统一在 custom_page_cycle_next() (custom.c),
 *   触摸 mai_car 与长按上键共用, 避免两处维护循环表。
 * ============================================================ */
static void key_ui_up_short(void)
{
    /* 上键短按: 暂未使用 */
}

static void key_ui_up_long(void)
{
    SV_LOG_INFO("[KEY_UI] UP LONG -> cycle page");
    custom_page_cycle_next();            /* 与触摸 mai_car 共用同一套轮询 */
}

static void key_ui_down_short(void)
{
    /* 下键短按: 暂未使用 */
}

static void key_ui_down_long(void)
{
    /* 下键长按: 暂未使用 */
}

static void key_ui_ok_short(void)
{
    /* OK 键短按: 暂未使用 */
}

static void key_ui_ok_long(void)
{
    /* OK 键长按: 暂未使用 */
}

static void key_ui_rid_short(void)
{
    /* RID 键短按: 暂未使用 */
}

static void key_ui_rid_long(void)
{
    /* RID 键长按: 暂未使用 */
}

/* ============================================================
 * 状态机分发: (key id, evt) → handler
 * ============================================================ */
static void key_ui_dispatch(app_key_id_t id, app_key_evt_t evt)
{
    /* 只处理短按/长按; 松开/重复忽略 */
    if ((evt != APP_KEY_EVT_SHORT) && (evt != APP_KEY_EVT_LONG)) {
        return;
    }

    switch (id) {
    case APP_KEY_ID_SK_UP:
        if (evt == APP_KEY_EVT_SHORT) key_ui_up_short();
        else                          key_ui_up_long();
        break;
    case APP_KEY_ID_SK_DOWN:
        if (evt == APP_KEY_EVT_SHORT) key_ui_down_short();
        else                          key_ui_down_long();
        break;
    case APP_KEY_ID_SK_OK:
        if (evt == APP_KEY_EVT_SHORT) key_ui_ok_short();
        else                          key_ui_ok_long();
        break;
    case APP_KEY_ID_SK_RID:
        if (evt == APP_KEY_EVT_SHORT) key_ui_rid_short();
        else                          key_ui_rid_long();
        break;
    default:
        break;
    }
}

/* ============================================================
 * 对外接口
 * ============================================================ */

/** @brief 按键回调 (App 线程, 只入队) */
static void app_key_ui_cb(app_key_id_t id, app_key_evt_t evt)
{
    key_ui_enqueue(id, evt);
}

void app_key_ui_init(void)
{
    s_q_head = 0U;
    s_q_tail = 0U;
    app_key_set_callback(app_key_ui_cb);
}

void app_key_ui_process(void)
{
    key_ui_event_t e;

    while (key_ui_dequeue(&e) != 0U) {
        key_ui_dispatch(e.id, e.evt);
    }
}
