/**
 * @file app_menu_page.c
 * @brief 菜单页面实现：子界面切换（事件触发与跳转分离）+ 菜单控制框架
 *
 * 分层: 触摸回调 / 按键 handler → app_menu_ui_req(evt) → app_menu_ui_loop()
 *       事件来源只发请求, 跳转统一在 LVGL 线程执行, 便于触摸→按键迁移。
 */
#include "app_menu_page.h"
#include "app_ui_optimize_api.h"        /* UI 优化公共 API */
#include "../var/hmi_widgets.h"         /* g_widgets_two_point_page (控件句柄) */
#include "common_log.h"
#include "custom.h"                     /* custom_page_cycle_next: 界面轮询切换 */
#include "sv_server_bluetooth.h"        /* sv_server_bluetooth_send_cmd: 蓝牙命令下发 */
#include <string.h>
#include <stdio.h>

/* 菜单共享状态 (头文件 extern 声明, 此处提供定义; 数据本体由 hmi_var.c 维护) */
hmi_focus_kind_t s_focus_kind  = HMI_FOCUS_TAB;
hmi_menu_tab_t   s_focus_tab   = HMI_MENU_TAB_SCAN;

/* 蓝牙显示缓存 (本模块定义, sv_hmi_var_on_bt_event 填充) */
char              s_scan_names[HMI_SCAN_MAX_DEV][32] = {{0}};
sv_bt_dev_role_t  s_scan_roles[HMI_SCAN_MAX_DEV]     = {0};
sv_uint8_t        s_scan_macs[HMI_SCAN_MAX_DEV][6]   = {{0}};
sv_uint32_t       s_scan_total  = 0U;
sv_uint32_t       s_scan_page   = 0U;
sv_uint8_t        s_cached_media_status = 0U;

/* 通讯录/通话记录缓存 (头文件 extern; 点击拨号用) */
char              s_pb_names[HMI_PB_MAX_ENTRIES][SV_BT_PBAP_FIELD_MAX_LEN]   = {{0}};
char              s_pb_numbers[HMI_PB_MAX_ENTRIES][SV_BT_PBAP_FIELD_MAX_LEN] = {{0}};
char              s_cr_names[HMI_PB_MAX_ENTRIES][SV_BT_PBAP_FIELD_MAX_LEN]   = {{0}};
char              s_cr_numbers[HMI_PB_MAX_ENTRIES][SV_BT_PBAP_FIELD_MAX_LEN] = {{0}};
sv_uint32_t       s_pb_total = 0U;
sv_uint32_t       s_pb_page  = 0U;
sv_uint32_t       s_cr_total = 0U;
sv_uint32_t       s_cr_page  = 0U;

/* 音乐信息缓存 (BLE 回调纯赋值, LVGL 线程刷新 UI) */
static char       s_music_song[SV_BT_LYRICS_TEXT_MAX_LEN]   = {0};   /* 歌名 */
static char       s_music_singer[SV_BT_LYRICS_TEXT_MAX_LEN] = {0};   /* 歌手/歌词 */
static volatile sv_uint8_t s_music_ui_dirty = 0U;
static volatile sv_uint8_t s_pb_ui_dirty = 0U;    /* 通讯录/通话记录数据变化 */
static sv_uint8_t s_cache_ear1_conn = 0U;   /* 耳机1连接状态(1=已连), 供连接时选 ear1/ear2 */
static sv_uint8_t s_intercom_on = 0U;        /* 对讲状态: 0=关闭(请开启), 1=开启(请关闭); 静态初值=重启默认关 */
static volatile sv_uint8_t s_scan_ui_dirty = 0U;   /* 扫描数据变化标志(底层线程置, LVGL线程清) */

static void intercom_state_reset(void);   /* 前向声明: init/menu_dispatch 中要用 */
static void menu_pb_dial_req(sv_uint32_t cmd_type);  /* 前向声明: menu_dispatch 拉数据用 */

/* ============================================================
 * 子界面切换: 事件触发与跳转分离
 *   所有子界面用统一配置表管理, 5 个选项的跳转逻辑完全一致;
 *   新增界面只需加一项配置, 不用改 switch。
 * ============================================================ */
typedef enum {
    MENU_SUB_NONE = 0,           /* 主界面(无浮层) */
    MENU_SUB_SETTING,            /* seting_ctr */
    MENU_SUB_SCAN,               /* scan_ctr */
    MENU_SUB_PHONE,              /* phone_ctr */
    MENU_SUB_PHONE_HIS,          /* phone_hist_ctr */
    MENU_SUB_MUSIC,              /* musc_ctr */
    MENU_SUB_EAR,                /* ear_ctr */
    MENU_SUB_COUNT,
} menu_sub_page_t;

/** @brief 子界面配置: 事件 → 目标浮层 (统一跳转表) */
typedef struct {
    app_menu_ui_evt_t  evt;      /* 触发事件 */
    menu_sub_page_t    target;   /* 目标子界面 */
} menu_jump_item_t;

static const menu_jump_item_t s_jump_table[] = {
    { APP_MENU_UI_EVT_MAIN_TO_SETTING, MENU_SUB_SETTING   },
    { APP_MENU_UI_EVT_GOTO_SCAN,       MENU_SUB_SCAN      },
    { APP_MENU_UI_EVT_GOTO_PHONE,      MENU_SUB_PHONE     },
    { APP_MENU_UI_EVT_GOTO_PHONE_HIS,  MENU_SUB_PHONE_HIS },
    { APP_MENU_UI_EVT_GOTO_MUSIC,      MENU_SUB_MUSIC     },
    { APP_MENU_UI_EVT_GOTO_EAR,        MENU_SUB_EAR       },
    { APP_MENU_UI_EVT_BACK,            MENU_SUB_SETTING   },  /* 统一返回设置页 */
};

#define MENU_UI_QUEUE_SIZE  8U

typedef struct {
    uint8_t          q[MENU_UI_QUEUE_SIZE];  /* 事件环形队列 */
    volatile uint8_t q_head;                 /* App线程写 */
    volatile uint8_t q_tail;                 /* LVGL线程读 */
    menu_sub_page_t  sub;        /* 当前浮层 */
    uint8_t          scanning;   /* 1=扫描中 */
    uint8_t          scan_page;  /* 扫描结果页码 */
} app_menu_ui_ctx_t;

static app_menu_ui_ctx_t s_menu_ui = {
    .sub = MENU_SUB_NONE,
};

/** @brief 纯跳转层: 按配置表显隐所有浮层, 不产生事件 */
static void app_menu_ui_show(menu_sub_page_t page)
{
    hmi_page_two_point_page_widgets_t *w = &g_widgets_two_point_page;
    lv_obj_t * const s_ctr[] = {
        NULL,                       /* MENU_SUB_NONE */
        NULL,                       /* MENU_SUB_SETTING (下面单独处理) */
        w->ui_scan_ctr,             /* MENU_SUB_SCAN */
        w->ui_phone_ctr,            /* MENU_SUB_PHONE */
        w->ui_phone_hist_ctr,       /* MENU_SUB_PHONE_HIS */
        w->ui_musc_ctr,             /* MENU_SUB_MUSIC */
        w->ui_ear_ctr,              /* MENU_SUB_EAR */
    };
    sv_uint32_t i;

    s_menu_ui.sub = page;

    /* seting_ctr 在 MAIN_TO_SETTING 与 BACK 时显示, 进入子页时隐藏 */
    if (w->ui_seting_ctr != NULL) {
        if (page == MENU_SUB_SETTING) lv_obj_clear_flag(w->ui_seting_ctr, LV_OBJ_FLAG_HIDDEN);
        else                          lv_obj_add_flag(w->ui_seting_ctr, LV_OBJ_FLAG_HIDDEN);
    }

    /* 其余 5 个子界面: 目标页显示, 其它隐藏 (统一循环) */
    for (i = 2U; i < (sv_uint32_t)MENU_SUB_COUNT; i++) {
        if (s_ctr[i] != NULL) {
            if ((sv_uint32_t)page == i) lv_obj_clear_flag(s_ctr[i], LV_OBJ_FLAG_HIDDEN);
            else                        lv_obj_add_flag(s_ctr[i], LV_OBJ_FLAG_HIDDEN);
        }
    }
    SV_LOG_INFO("[MENU_UI] sub page -> %d", (int)page);
}

/**
 * @brief 刷新扫描设备列表 UI (LVGL 线程调用)
 * @note  把缓存的 s_scan_names[] 写到 ui_scan_name_1~5, 空槽显示空白
 */
static void menu_scan_ui_refresh(void)
{
    hmi_page_two_point_page_widgets_t *w = &g_widgets_two_point_page;
    lv_obj_t *labels[5];
    sv_uint32_t i;

    labels[0] = w->ui_scan_name_1;
    labels[1] = w->ui_scan_name_2;
    labels[2] = w->ui_scan_name_3;
    labels[3] = w->ui_scan_name_4;
    labels[4] = w->ui_scan_name_5;

    for (i = 0U; i < 5U; i++) {
        sv_uint32_t idx = s_scan_page + i;        /* 与点击连接 hmi_on_scan_label_clicked 索引一致 */
        const char *text = (idx < s_scan_total) ? (const char *)s_scan_names[idx] : "";
        if (labels[i] != NULL) {
            app_ui_optimize_label_set_text_if_changed(labels[i], text);   /* LVGL 内部有差异检测, 相同不重绘 */
        }
    }
    SV_LOG_INFO("[MENU_UI] scan UI refresh total=%u page=%u",
                (unsigned int)s_scan_total, (unsigned int)s_scan_page);
}

/** @brief 音乐信息 UI 刷新 (LVGL 线程: 歌名→name_text, 歌手→lyrics_text) */
static void menu_music_ui_refresh(void)
{
    hmi_page_two_point_page_widgets_t *w = &g_widgets_two_point_page;

    if (w->ui_musc_name_text != NULL) {
        app_ui_optimize_label_set_text_if_changed(w->ui_musc_name_text, s_music_song);
    }
    if (w->ui_musc_lyrics_text != NULL) {
        app_ui_optimize_label_set_text_if_changed(w->ui_musc_lyrics_text, s_music_singer);
    }
    SV_LOG_INFO("[MENU_UI] music UI refresh: %s / %s", s_music_song, s_music_singer);
}

/** @brief 通讯录/通话记录 UI 刷新 (LVGL 线程: name_x 显示姓名, 空槽清空) */
static void menu_pb_ui_refresh(void)
{
    hmi_page_two_point_page_widgets_t *w = &g_widgets_two_point_page;
    lv_obj_t *pb_labels[5];
    lv_obj_t *cr_labels[5];
    sv_uint32_t i;

    pb_labels[0] = w->ui_phon_name_1;  pb_labels[1] = w->ui_phon_name_2;
    pb_labels[2] = w->ui_phon_name_3;  pb_labels[3] = w->ui_phon_name_4;
    pb_labels[4] = w->ui_phon_name_5;
    cr_labels[0] = w->ui_phon_his_name_1;  cr_labels[1] = w->ui_phon_his_name_2;
    cr_labels[2] = w->ui_phon_his_name_3;  cr_labels[3] = w->ui_phon_his_name_4;
    cr_labels[4] = w->ui_phon_his_name_5;

    for (i = 0U; i < 5U; i++) {
        sv_uint32_t pidx = s_pb_page + i;
        sv_uint32_t cidx = s_cr_page + i;
        const char *ptext = (pidx < s_pb_total) ? (const char *)s_pb_names[pidx] : "";
        const char *ctext = (cidx < s_cr_total) ? (const char *)s_cr_names[cidx] : "";
        if (pb_labels[i] != NULL) app_ui_optimize_label_set_text_if_changed(pb_labels[i], ptext);
        if (cr_labels[i] != NULL) app_ui_optimize_label_set_text_if_changed(cr_labels[i], ctext);
    }
    SV_LOG_INFO("[MENU_UI] phone UI refresh: pb=%u cr=%u",
                (unsigned int)s_pb_total, (unsigned int)s_cr_total);
}

/* ---- 事件名 (日志用, 便于直接识别是哪个控件/动作) ---- */
static const char *menu_evt_name(app_menu_ui_evt_t evt)
{
    switch (evt) {
    case APP_MENU_UI_EVT_MAIN_TO_SETTING:  return "MAIN_TO_SETTING";
    case APP_MENU_UI_EVT_GOTO_SCAN:        return "GOTO_SCAN";
    case APP_MENU_UI_EVT_GOTO_PHONE:       return "GOTO_PHONE";
    case APP_MENU_UI_EVT_GOTO_PHONE_HIS:   return "GOTO_PHONE_HIS";
    case APP_MENU_UI_EVT_GOTO_MUSIC:       return "GOTO_MUSIC";
    case APP_MENU_UI_EVT_GOTO_EAR:         return "GOTO_EAR";
    case APP_MENU_UI_EVT_BACK:             return "BACK";
    case APP_MENU_UI_EVT_TIME_TEXT_CLICK:  return "TIME_TEXT";
    case APP_MENU_UI_EVT_PAGE_CYCLE:       return "PAGE_CYCLE";
    case APP_MENU_UI_EVT_MUSIC_PREV:       return "MUSIC_PREV";
    case APP_MENU_UI_EVT_MUSIC_NEXT:       return "MUSIC_NEXT";
    case APP_MENU_UI_EVT_LEFT_CAR_CLICK:   return "LEFT_CAR";
    case APP_MENU_UI_EVT_RIGHT_CAR_CLICK:  return "RIGHT_CAR";
    case APP_MENU_UI_EVT_SCAN_START:       return "SCAN_START";
    case APP_MENU_UI_EVT_SCAN_STOP:        return "SCAN_STOP";
    case APP_MENU_UI_EVT_SCAN_PREV:        return "SCAN_PREV";
    case APP_MENU_UI_EVT_SCAN_NEXT:        return "SCAN_NEXT";
    case APP_MENU_UI_EVT_SCAN_CONNECT_DEV0: return "CONNECT_DEV0";
    case APP_MENU_UI_EVT_SCAN_CONNECT_DEV1: return "CONNECT_DEV1";
    case APP_MENU_UI_EVT_SCAN_CONNECT_DEV2: return "CONNECT_DEV2";
    case APP_MENU_UI_EVT_SCAN_CONNECT_DEV3: return "CONNECT_DEV3";
    case APP_MENU_UI_EVT_SCAN_CONNECT_DEV4: return "CONNECT_DEV4";
    case APP_MENU_UI_EVT_EAR_SWITCH_CLICK:  return "EAR_SWITCH";
    case APP_MENU_UI_EVT_PHONE_DIAL0:
    case APP_MENU_UI_EVT_PHONE_DIAL1:
    case APP_MENU_UI_EVT_PHONE_DIAL2:
    case APP_MENU_UI_EVT_PHONE_DIAL3:
    case APP_MENU_UI_EVT_PHONE_DIAL4:       return "PHONE_DIAL";
    case APP_MENU_UI_EVT_CALL_DIAL0:
    case APP_MENU_UI_EVT_CALL_DIAL1:
    case APP_MENU_UI_EVT_CALL_DIAL2:
    case APP_MENU_UI_EVT_CALL_DIAL3:
    case APP_MENU_UI_EVT_CALL_DIAL4:       return "CALL_DIAL";
    default:                               return "NONE";
    }
}

static void menu_dispatch(app_menu_ui_evt_t evt);   /* 前向声明 */

/* ---- 触摸事件触发层: 回调在 LVGL 线程, 直接同步分发(立即响应, 不排队) ---- */
static void app_menu_click_cb(lv_event_t *e)
{
    app_menu_ui_evt_t evt = (app_menu_ui_evt_t)(uintptr_t)lv_event_get_user_data(e);
    SV_LOG_INFO("[MENU_UI] CLICK evt=%d(%s) sub=%d obj=%p",
                (int)evt, menu_evt_name(evt), (int)s_menu_ui.sub,
                lv_event_get_target(e));
    menu_dispatch(evt);          /* 立即执行, 不经队列, 避免堆积延迟 */
}

static void app_menu_bind_click(lv_obj_t *obj, app_menu_ui_evt_t evt)
{
    if (obj == NULL) {
        SV_LOG_INFO("[MENU_UI] BIND FAIL evt=%s obj=NULL", menu_evt_name(evt));
        return;
    }
    lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(obj, app_menu_click_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)evt);
    SV_LOG_INFO("[MENU_UI] BIND evt=%d(%s) obj=%p", (int)evt, menu_evt_name(evt), obj);
}

void app_menu_ui_bind_clicks(void)
{
    hmi_page_two_point_page_widgets_t *w = &g_widgets_two_point_page;

    /* 主界面入口:
       mai_car        → 界面轮询切换 (与长按上键共用)
       two_point_time_text → 进入/退出菜单 */
    app_menu_bind_click(w->ui_mai_car,             APP_MENU_UI_EVT_PAGE_CYCLE);
    app_menu_bind_click(w->ui_two_point_time_text, APP_MENU_UI_EVT_TIME_TEXT_CLICK);

    /* 设置界面 5 个选项: 统一绑定, 事件不同但处理逻辑共用跳转表 */
    app_menu_bind_click(w->ui_seting_scan_tile,      APP_MENU_UI_EVT_GOTO_SCAN);
    app_menu_bind_click(w->ui_seting_phone_tile,     APP_MENU_UI_EVT_GOTO_PHONE);
    app_menu_bind_click(w->ui_seting_phone_his_tile, APP_MENU_UI_EVT_GOTO_PHONE_HIS);
    app_menu_bind_click(w->ui_seting_musc_tile,      APP_MENU_UI_EVT_GOTO_MUSIC);
    app_menu_bind_click(w->ui_seting_ear_tile,       APP_MENU_UI_EVT_GOTO_EAR);

    /* 主界面左右汽车按钮: 仅 MUSIC 页播放/停止 */
    app_menu_bind_click(w->ui_left_car,    APP_MENU_UI_EVT_LEFT_CAR_CLICK);
    app_menu_bind_click(w->ui_right_car,   APP_MENU_UI_EVT_RIGHT_CAR_CLICK);

    /* 扫描控制: two_point_left_led=开始 / two_point_right_led=停止 */
    app_menu_bind_click(w->ui_two_point_left_led,  APP_MENU_UI_EVT_SCAN_START);
    app_menu_bind_click(w->ui_two_point_right_led, APP_MENU_UI_EVT_SCAN_STOP);

    /* 扫描界面: 翻页 + 5 个设备点击连接 */
    app_menu_bind_click(w->ui_scan_behend, APP_MENU_UI_EVT_SCAN_PREV);
    app_menu_bind_click(w->ui_scan_next,   APP_MENU_UI_EVT_SCAN_NEXT);
    app_menu_bind_click(w->ui_scan_dev_1,  APP_MENU_UI_EVT_SCAN_CONNECT_DEV0);
    app_menu_bind_click(w->ui_scan_dev_2,  APP_MENU_UI_EVT_SCAN_CONNECT_DEV1);
    app_menu_bind_click(w->ui_scan_dev_3,  APP_MENU_UI_EVT_SCAN_CONNECT_DEV2);
    app_menu_bind_click(w->ui_scan_dev_4,  APP_MENU_UI_EVT_SCAN_CONNECT_DEV3);
    app_menu_bind_click(w->ui_scan_dev_5,  APP_MENU_UI_EVT_SCAN_CONNECT_DEV4);

    /* 音乐界面: 上一曲/下一曲 */
    app_menu_bind_click(w->ui_musc_behend, APP_MENU_UI_EVT_MUSIC_PREV);
    app_menu_bind_click(w->ui_musc_next,   APP_MENU_UI_EVT_MUSIC_NEXT);

    /* 对讲界面 ear_switch 点击 → 切换对讲 */
    app_menu_bind_click(w->ui_ear_switch,  APP_MENU_UI_EVT_EAR_SWITCH_CLICK);

    /* 通讯录: 点击名字拨号 */
    app_menu_bind_click(w->ui_phon_name_1, APP_MENU_UI_EVT_PHONE_DIAL0);
    app_menu_bind_click(w->ui_phon_name_2, APP_MENU_UI_EVT_PHONE_DIAL1);
    app_menu_bind_click(w->ui_phon_name_3, APP_MENU_UI_EVT_PHONE_DIAL2);
    app_menu_bind_click(w->ui_phon_name_4, APP_MENU_UI_EVT_PHONE_DIAL3);
    app_menu_bind_click(w->ui_phon_name_5, APP_MENU_UI_EVT_PHONE_DIAL4);

    /* 通话记录: 点击名字回拨 */
    app_menu_bind_click(w->ui_phon_his_name_1, APP_MENU_UI_EVT_CALL_DIAL0);
    app_menu_bind_click(w->ui_phon_his_name_2, APP_MENU_UI_EVT_CALL_DIAL1);
    app_menu_bind_click(w->ui_phon_his_name_3, APP_MENU_UI_EVT_CALL_DIAL2);
    app_menu_bind_click(w->ui_phon_his_name_4, APP_MENU_UI_EVT_CALL_DIAL3);
    app_menu_bind_click(w->ui_phon_his_name_5, APP_MENU_UI_EVT_CALL_DIAL4);
}

void app_menu_ui_init(void)
{
    s_menu_ui.q_head = 0U;
    s_menu_ui.q_tail = 0U;
    s_menu_ui.sub = MENU_SUB_NONE;
    s_menu_ui.scanning = 0U;
    s_menu_ui.scan_page = 0U;
    intercom_state_reset();      /* 对讲默认关闭: ear_switch 显示"请开启"(重启亦如此) */
    app_menu_ui_show(MENU_SUB_NONE);
}

void app_menu_ui_req(app_menu_ui_evt_t evt)
{
    uint8_t next;

    if (evt == APP_MENU_UI_EVT_NONE) return;
    next = (uint8_t)((s_menu_ui.q_head + 1U) % MENU_UI_QUEUE_SIZE);
    if (next == s_menu_ui.q_tail) {
        SV_LOG_INFO("[MENU_UI] QUEUE FULL, drop evt=%s", menu_evt_name(evt));
        return;   /* 队列满, 丢弃(不阻塞App线程) */
    }
    s_menu_ui.q[s_menu_ui.q_head] = (uint8_t)evt;
    s_menu_ui.q_head = next;                /* 只置索引, 不碰 LVGL */
    SV_LOG_INFO("[MENU_UI] ENQUEUE evt=%s h=%u t=%u", menu_evt_name(evt),
                (unsigned int)s_menu_ui.q_head, (unsigned int)s_menu_ui.q_tail);
}

/**
 * @brief 事件分发: 跳转 + 动作 (LVGL 线程执行)
 * @note  触摸回调直接同步调用本函数(立即响应); 按键走队列后由 process 调用。
 */
static void menu_dispatch(app_menu_ui_evt_t evt)
{
    sv_uint32_t i;
    int handled = 0;

    SV_LOG_INFO("[MENU_UI] DISPATCH evt=%d(%s) sub=%d", (int)evt, menu_evt_name(evt), (int)s_menu_ui.sub);

    /* 1) 统一跳转: 查配置表 */
    for (i = 0U; i < sizeof(s_jump_table)/sizeof(s_jump_table[0]); i++) {
        if (s_jump_table[i].evt == evt) {
            if (evt == APP_MENU_UI_EVT_GOTO_SCAN) {
                s_menu_ui.scanning = 1U;
                s_menu_ui.scan_page = 0U;
                s_scan_ui_dirty = 1U;    /* 进扫描页刷新列表 */
            }
            if (evt == APP_MENU_UI_EVT_GOTO_PHONE) {
                /* 进通讯录: 清缓存+清空显示 + 拉取电话本 */
                s_pb_total = 0U;
                s_pb_page  = 0U;
                s_pb_ui_dirty = 1U;
                menu_pb_dial_req(SV_BT_CMD_PBAP_ACCESS);
            }
            if (evt == APP_MENU_UI_EVT_GOTO_PHONE_HIS) {
                /* 进通话记录: 清缓存+清空显示 + 拉取记录 */
                s_cr_total = 0U;
                s_cr_page  = 0U;
                s_pb_ui_dirty = 1U;
                menu_pb_dial_req(SV_BT_CMD_QUERY_ALL_CALL);
            }
            if (s_jump_table[i].target == MENU_SUB_EAR) {
                intercom_state_reset();  /* 进对讲界面: 默认关闭 + "请开启" */
            }
            app_menu_ui_show(s_jump_table[i].target);
            handled = 1;
            break;
        }
    }
    if (handled != 0) return;

    /* 2) 动作事件 */
    switch (evt) {
    /* mai_car: 界面轮询切换 (与长按上键共用同一套逻辑) */
    case APP_MENU_UI_EVT_PAGE_CYCLE:
        custom_page_cycle_next();
        break;

    /* two_point_time_text 统一入口: 主界面→进菜单, 菜单内→返回上一级 */
    case APP_MENU_UI_EVT_TIME_TEXT_CLICK:
        if (s_menu_ui.sub == MENU_SUB_NONE) {
            app_menu_ui_show(MENU_SUB_SETTING);          /* 进菜单 */
        } else if (s_menu_ui.sub == MENU_SUB_SETTING) {
            app_menu_ui_show(MENU_SUB_NONE);             /* 设置页 → 退出菜单 */
        } else {
            app_menu_ui_show(MENU_SUB_SETTING);          /* 子界面 → 返回设置页 */
        }
        break;

    /* 音乐界面: 上一曲/下一曲 (MUSIC 页有效) */
    case APP_MENU_UI_EVT_MUSIC_PREV:
        if (s_menu_ui.sub == MENU_SUB_MUSIC) {
            hmi_music_control(SV_BT_CMD_MEDIA_PREV);
            SV_LOG_INFO("[MENU_UI] Action: music prev");
        }
        break;
    case APP_MENU_UI_EVT_MUSIC_NEXT:
        if (s_menu_ui.sub == MENU_SUB_MUSIC) {
            hmi_music_control(SV_BT_CMD_MEDIA_NEXT);
            SV_LOG_INFO("[MENU_UI] Action: music next");
        }
        break;

    case APP_MENU_UI_EVT_LEFT_CAR_CLICK:
        if (s_menu_ui.sub == MENU_SUB_MUSIC) {
            hmi_music_control(SV_BT_CMD_MEDIA_PLAY);
            SV_LOG_INFO("[MENU_UI] Action: music play");
        } else {
            SV_LOG_INFO("[MENU_UI] IGNORE LEFT_CAR: sub=%d (need MUSIC)", (int)s_menu_ui.sub);
        }
        break;

    case APP_MENU_UI_EVT_RIGHT_CAR_CLICK:
        if (s_menu_ui.sub == MENU_SUB_MUSIC) {
            hmi_music_control(SV_BT_CMD_MEDIA_PAUSE);
            SV_LOG_INFO("[MENU_UI] Action: music pause");
        } else {
            SV_LOG_INFO("[MENU_UI] IGNORE RIGHT_CAR: sub=%d (need MUSIC)", (int)s_menu_ui.sub);
        }
        break;

    /* 扫描控制: two_point_left_led / two_point_right_led, 只在 SCAN 页有效 */
    case APP_MENU_UI_EVT_SCAN_START:
        if (s_menu_ui.sub == MENU_SUB_SCAN) {
            hmi_on_switch_1_on();        /* 开始扫描 */
            s_menu_ui.scanning = 1U;
            s_menu_ui.scan_page = 0U;
            SV_LOG_INFO("[MENU_UI] Action: scan start (LED)");
        }
        break;

    case APP_MENU_UI_EVT_SCAN_STOP:
        if (s_menu_ui.sub == MENU_SUB_SCAN) {
            hmi_on_switch_1_off();       /* 停止扫描 */
            s_menu_ui.scanning = 0U;
            SV_LOG_INFO("[MENU_UI] Action: scan stop (LED)");
        }
        break;

    case APP_MENU_UI_EVT_SCAN_PREV:
        if ((s_menu_ui.sub == MENU_SUB_SCAN) && (s_menu_ui.scan_page > 0U)) {
            s_menu_ui.scan_page--;
            s_scan_ui_dirty = 1U;
            SV_LOG_INFO("[MENU_UI] scan page -> %u", (unsigned int)s_menu_ui.scan_page);
        }
        break;
    case APP_MENU_UI_EVT_SCAN_NEXT:
        if ((s_menu_ui.sub == MENU_SUB_SCAN) && (s_menu_ui.scan_page < 4U)) {
            s_menu_ui.scan_page++;
            s_scan_ui_dirty = 1U;
            SV_LOG_INFO("[MENU_UI] scan page -> %u", (unsigned int)s_menu_ui.scan_page);
        }
        break;

    case APP_MENU_UI_EVT_SCAN_CONNECT_DEV0:
    case APP_MENU_UI_EVT_SCAN_CONNECT_DEV1:
    case APP_MENU_UI_EVT_SCAN_CONNECT_DEV2:
    case APP_MENU_UI_EVT_SCAN_CONNECT_DEV3:
    case APP_MENU_UI_EVT_SCAN_CONNECT_DEV4:
        if (s_menu_ui.sub == MENU_SUB_SCAN) {
            sv_uint32_t dev = (sv_uint32_t)(evt - APP_MENU_UI_EVT_SCAN_CONNECT_DEV0);
            SV_LOG_INFO("[MENU_UI] Action: connect dev%u total=%u page=%u",
                        (unsigned int)dev, (unsigned int)s_scan_total, (unsigned int)s_menu_ui.scan_page);
            hmi_on_scan_label_clicked(dev);
        } else {
            SV_LOG_INFO("[MENU_UI] IGNORE CONNECT: sub=%d (need SCAN)", (int)s_menu_ui.sub);
        }
        break;

    case APP_MENU_UI_EVT_EAR_SWITCH_CLICK:
        if (s_menu_ui.sub == MENU_SUB_EAR) {
            app_menu_intercom_toggle();   /* 触摸/按键统一接口 */
        } else {
            SV_LOG_INFO("[MENU_UI] IGNORE EAR_SWITCH: sub=%d (need EAR)", (int)s_menu_ui.sub);
        }
        break;

    /* 通讯录拨号: 点击 name_1~5 */
    case APP_MENU_UI_EVT_PHONE_DIAL0:
    case APP_MENU_UI_EVT_PHONE_DIAL1:
    case APP_MENU_UI_EVT_PHONE_DIAL2:
    case APP_MENU_UI_EVT_PHONE_DIAL3:
    case APP_MENU_UI_EVT_PHONE_DIAL4:
        if (s_menu_ui.sub == MENU_SUB_PHONE) {
            sv_uint32_t idx = (sv_uint32_t)(evt - APP_MENU_UI_EVT_PHONE_DIAL0);
            SV_LOG_INFO("[MENU_UI] Action: phone dial%u total=%u page=%u",
                        (unsigned int)idx, (unsigned int)s_pb_total, (unsigned int)s_pb_page);
            hmi_phonebook_dial(idx);
        } else {
            SV_LOG_INFO("[MENU_UI] IGNORE PHONE_DIAL: sub=%d (need PHONE)", (int)s_menu_ui.sub);
        }
        break;

    /* 通话记录回拨: 点击 name_1~5 */
    case APP_MENU_UI_EVT_CALL_DIAL0:
    case APP_MENU_UI_EVT_CALL_DIAL1:
    case APP_MENU_UI_EVT_CALL_DIAL2:
    case APP_MENU_UI_EVT_CALL_DIAL3:
    case APP_MENU_UI_EVT_CALL_DIAL4:
        if (s_menu_ui.sub == MENU_SUB_PHONE_HIS) {
            sv_uint32_t idx = (sv_uint32_t)(evt - APP_MENU_UI_EVT_CALL_DIAL0);
            SV_LOG_INFO("[MENU_UI] Action: call dial%u total=%u page=%u",
                        (unsigned int)idx, (unsigned int)s_cr_total, (unsigned int)s_cr_page);
            hmi_callrecord_dial(idx);
        } else {
            SV_LOG_INFO("[MENU_UI] IGNORE CALL_DIAL: sub=%d (need PHONE_HIS)", (int)s_menu_ui.sub);
        }
        break;

    default:
        break;
    }
}

void app_menu_ui_loop(void)
{
    app_menu_ui_evt_t evt;

    /* 门控: 仅在菜单已打开(处于设置/子界面)时刷新, 否则不刷新、不占绘制预算 */
    if (s_menu_ui.sub == MENU_SUB_NONE) return;

    /* 扫描数据变化 → 在 LVGL 线程刷新 UI */
    if (s_scan_ui_dirty != 0U) {
        s_scan_ui_dirty = 0U;
        menu_scan_ui_refresh();
    }

    /* 音乐信息变化 → 在 LVGL 线程刷新歌名/歌手 */
    if (s_music_ui_dirty != 0U) {
        s_music_ui_dirty = 0U;
        menu_music_ui_refresh();
    }

    /* 通讯录/通话记录变化 → 在 LVGL 线程刷新姓名 */
    if (s_pb_ui_dirty != 0U) {
        s_pb_ui_dirty = 0U;
        menu_pb_ui_refresh();
    }

    if (s_menu_ui.q_tail == s_menu_ui.q_head) return;   /* 空 */
    evt = (app_menu_ui_evt_t)s_menu_ui.q[s_menu_ui.q_tail];
    s_menu_ui.q_tail = (uint8_t)((s_menu_ui.q_tail + 1U) % MENU_UI_QUEUE_SIZE);
    menu_dispatch(evt);                 /* 按键事件: 从队列取出后分发 */
}

/* ============================================================
 * 蓝牙数据缓存 (由 app_bt.c 转发的事件填充, 供菜单点击连接使用)
 * ============================================================ */
/** @brief MAC 字符串("8A:07:...")转 6 字节二进制 */
static void menu_mac_str_to_bin(const sv_uint8_t *str, sv_uint8_t bin[6])
{
    sv_uint32_t i;
    for (i = 0U; i < 6U; i++) {
        sv_uint8_t c = str[i * 3U];
        bin[i] = (sv_uint8_t)(((c >= 'A') ? (c - 'A' + 10U) : (c - '0')) << 4);
        c = str[i * 3U + 1U];
        bin[i] |= (sv_uint8_t)((c >= 'A') ? (c - 'A' + 10U) : (c - '0'));
    }
}

/**
 * @brief 蓝牙事件回调: 缓存扫描结果
 * @warning 运行在 BLE 协议栈回调上下文(栈很小): 只做纯赋值/定长拷贝,
 *          禁止 SV_LOG_INFO / snprintf 等格式化(耗栈数百字节, 会栈溢出 HardFault)。
 */
void sv_hmi_var_on_bt_event(sv_bluetooth_event_data_t *event)
{
    sv_uint32_t i;

    if (event == SV_NULL) return;

    if (event->event == SV_BT_EVENT_SCAN_RESULT) {
        /* 逐条追加有效设备: 定长拷贝, 不用 snprintf(省栈) */
        if ((event->data.scan.is_valid != 0U) && (s_scan_total < HMI_SCAN_MAX_DEV)) {
            sv_uint32_t idx = s_scan_total;
            for (i = 0U; (i < (sizeof(s_scan_names[idx]) - 1U)) &&
                         (event->data.scan.name[i] != 0U); i++) {
                s_scan_names[idx][i] = (char)event->data.scan.name[i];
            }
            s_scan_names[idx][i] = '\0';
            s_scan_roles[idx] = event->data.scan.dev_role;
            menu_mac_str_to_bin(event->data.scan.mac, s_scan_macs[idx]);
            s_scan_total++;
            s_scan_ui_dirty = 1U;        /* 通知 LVGL 线程刷新 UI */
        }
    } else if (event->event == SV_BT_EVENT_CMD_DONE) {
        /* 开始扫描命令完成 → 清空旧列表, 从头累积 */
        if (event->data.cmd_done.cmd_type == SV_BT_CMD_START_SCAN) {
            s_scan_total = 0U;
            s_scan_page  = 0U;
        }
    } else if (event->event == SV_BT_EVENT_MEDIA_STATUS) {
        s_cached_media_status = (sv_uint8_t)event->data.media_status.status;
    } else if (event->event == SV_BT_EVENT_LYRICS) {
        /* 歌词/歌名: 纯定长拷贝 (底层回调禁格式化), 歌名→name_text, 歌手→lyrics_text */
        sv_uint32_t n = event->data.lyrics.song_len;
        sv_uint32_t m = event->data.lyrics.singer_len;
        if (n > (SV_BT_LYRICS_TEXT_MAX_LEN - 1U)) n = SV_BT_LYRICS_TEXT_MAX_LEN - 1U;
        if (m > (SV_BT_LYRICS_TEXT_MAX_LEN - 1U)) m = SV_BT_LYRICS_TEXT_MAX_LEN - 1U;
        for (i = 0U; i < n; i++) s_music_song[i] = (char)event->data.lyrics.song_name[i];
        s_music_song[n] = '\0';
        for (i = 0U; i < m; i++) s_music_singer[i] = (char)event->data.lyrics.singer_name[i];
        s_music_singer[m] = '\0';
        s_music_ui_dirty = 1U;
    } else if ((event->event == SV_BT_EVENT_CONNECT_EAR1) ||
               (event->event == SV_BT_EVENT_DISCONN_EAR1)) {
        /* 缓存耳机1连接状态: 连接设备时据此选 ear1/ear2 */
        s_cache_ear1_conn = (event->data.ear1_conn.status != 0U) ? 1U : 0U;
    } else if ((event->event == SV_BT_EVENT_PBAP_PHONEBOOK) ||
               (event->event == SV_BT_EVENT_PBAP_CALLLOG)) {
        /* PBAP 姓名+号码缓存 (纯定长拷贝, 底层回调禁格式化):
           姓名 → name_x 显示, 号码 → 点击拨号用 */
        const sv_uint8_t *num_src;
        const sv_uint8_t *name_src;
        sv_uint8_t is_invalid;
        char *num_dst;
        char *name_dst;
        sv_uint32_t idx;

        if (event->event == SV_BT_EVENT_PBAP_PHONEBOOK) {
            num_src   = event->data.call_book.number;
            name_src  = event->data.call_book.name;
            is_invalid = event->data.call_book.is_invalid;
        } else {
            num_src   = event->data.call_record.number;
            name_src  = event->data.call_record.name;
            is_invalid = event->data.call_record.is_invalid;
        }
        if (is_invalid != 0) {
            return;   /* PBAP 首条常为无效占位, 跳过 */
        }
        if (event->event == SV_BT_EVENT_PBAP_PHONEBOOK) {
            idx = s_pb_total;
            if (idx >= HMI_PB_MAX_ENTRIES) return;
            num_dst  = s_pb_numbers[idx];
            name_dst = s_pb_names[idx];
            s_pb_total++;
        } else {
            idx = s_cr_total;
            if (idx >= HMI_PB_MAX_ENTRIES) return;
            num_dst  = s_cr_numbers[idx];
            name_dst = s_cr_names[idx];
            s_cr_total++;
        }
        /* 定长拷贝: 遇 0 停止, 最多 SV_BT_PBAP_FIELD_MAX_LEN-1 */
        for (i = 0U; (i < (SV_BT_PBAP_FIELD_MAX_LEN - 1U)) && (num_src[i] != 0U); i++) {
            num_dst[i] = (char)num_src[i];
        }
        num_dst[i] = '\0';
        for (i = 0U; (i < (SV_BT_PBAP_FIELD_MAX_LEN - 1U)) && (name_src[i] != 0U); i++) {
            name_dst[i] = (char)name_src[i];
        }
        name_dst[i] = '\0';
        s_pb_ui_dirty = 1U;   /* 通知 LVGL 线程刷新 name_x */
    }
}

/**
 * @brief 音乐播放/停止控制
 * @note  复用头文件声明 hmi_music_control(cmd_type), 命令由 process 传入
 */
void hmi_music_control(sv_uint32_t cmd_type)
{
    sv_bluetooth_cmd_cfg_t cmd;
    (void)memset(&cmd, 0, sizeof(cmd));
    cmd.cmd_type = (sv_uint8_t)cmd_type;
    SV_LOG_INFO("[MENU_UI] BT CMD: music cmd=%u", (unsigned int)cmd_type);
    (void)sv_server_bluetooth_send_cmd(&cmd);
}

/**
 * @brief 扫描设备点击: 按角色发连接命令 (复用头文件声明)
 * @param idx 当前页内索引 0~4
 */
void hmi_on_scan_label_clicked(sv_uint32_t idx)
{
    sv_uint32_t global_idx = s_scan_page + idx;   /* 每页 5 个设备 */

    if (global_idx >= s_scan_total) return;

    sv_bluetooth_cmd_cfg_t cmd;
    (void)memset(&cmd, 0, sizeof(cmd));

    switch (s_scan_roles[global_idx]) {
    case SV_BT_DEV_ROLE_PHONE:
        cmd.cmd_type = SV_BT_CMD_CONNECT_PHONE;
        break;
    case SV_BT_DEV_ROLE_EARPHONE:
        /* 对齐老工程: ear1 已被占用则连 ear2, 否则连 ear1 */
        cmd.cmd_type = (s_cache_ear1_conn != 0U) ? SV_BT_CMD_CONNECT_EARPHONE2
                                                 : SV_BT_CMD_CONNECT_EARPHONE1;
        break;
    default:
        SV_LOG_INFO("[MENU_UI] dev%u unknown role", (unsigned int)idx);
        return;
    }
    cmd.params.data = s_scan_macs[global_idx];
    cmd.params.len  = 6U;
    (void)sv_server_bluetooth_send_cmd(&cmd);
    SV_LOG_INFO("[MENU_UI] connect dev%u type=%u", (unsigned int)idx, (unsigned int)cmd.cmd_type);
}

/** @brief 开始扫描 (复用头文件声明, 供左键 SCAN 页调用) */
void hmi_on_switch_1_on(void)
{
    sv_bluetooth_cmd_cfg_t cmd;
    (void)memset(&cmd, 0, sizeof(cmd));
    cmd.cmd_type = SV_BT_CMD_START_SCAN;
    SV_LOG_INFO("[MENU_UI] BT CMD: START_SCAN");
    (void)sv_server_bluetooth_send_cmd(&cmd);
    s_scan_total = 0U;
    s_scan_page  = 0U;
}

/** @brief 停止扫描 (复用头文件声明, 供右键 SCAN 页调用) */
void hmi_on_switch_1_off(void)
{
    sv_bluetooth_cmd_cfg_t cmd;
    (void)memset(&cmd, 0, sizeof(cmd));
    cmd.cmd_type = SV_BT_CMD_STOP_SCAN;
    SV_LOG_INFO("[MENU_UI] BT CMD: STOP_SCAN");
    (void)sv_server_bluetooth_send_cmd(&cmd);
}

/* ============================================================
 * 拨号控制 (通讯录 / 通话记录): 发 SV_BT_CMD_HFP_DIAL + 号码
 * ============================================================ */
/** @brief 拉取电话本/通话记录: 发 PBAP_ACCESS / QUERY_ALL_CALL */
static void menu_pb_dial_req(sv_uint32_t cmd_type)
{
    sv_bluetooth_cmd_cfg_t cmd;
    (void)memset(&cmd, 0, sizeof(cmd));
    cmd.cmd_type = (sv_uint8_t)cmd_type;
    SV_LOG_INFO("[MENU_UI] BT CMD: PBAP req cmd=%u", (unsigned int)cmd_type);
    (void)sv_server_bluetooth_send_cmd(&cmd);
}
/** @brief 通话记录回拨: page_idx 为当前页内索引 0~4 (对齐老工程 hmi_callrecord_dial) */
void hmi_callrecord_dial(sv_uint32_t page_idx)
{
    sv_uint32_t idx = s_cr_page * 5U + page_idx;
    sv_bluetooth_cmd_cfg_t cmd;

    if (idx >= s_cr_total) return;
    if (s_cr_numbers[idx][0] == '\0') return;

    (void)memset(&cmd, 0, sizeof(cmd));
    cmd.cmd_type    = SV_BT_CMD_HFP_DIAL;
    cmd.params.data = (sv_uint8_t *)s_cr_numbers[idx];
    cmd.params.len  = (sv_uint32_t)strlen(s_cr_numbers[idx]);
    (void)sv_server_bluetooth_send_cmd(&cmd);
    SV_LOG_INFO("[MENU_UI] callrecord dial: %s", s_cr_numbers[idx]);
}

/** @brief 通讯录拨号: page_idx 为当前页内索引 0~4 */
void hmi_phonebook_dial(sv_uint32_t page_idx)
{
    sv_uint32_t idx = s_pb_page * 5U + page_idx;
    sv_bluetooth_cmd_cfg_t cmd;

    if (idx >= s_pb_total) return;
    if (s_pb_numbers[idx][0] == '\0') return;

    (void)memset(&cmd, 0, sizeof(cmd));
    cmd.cmd_type    = SV_BT_CMD_HFP_DIAL;
    cmd.params.data = (sv_uint8_t *)s_pb_numbers[idx];
    cmd.params.len  = (sv_uint32_t)strlen(s_pb_numbers[idx]);
    (void)sv_server_bluetooth_send_cmd(&cmd);
    SV_LOG_INFO("[MENU_UI] phonebook dial: %s", s_pb_numbers[idx]);
}

/* ============================================================
 * 双耳机对讲 (模块化: 状态管理 / 文本更新 / 命令控制)
 *   触摸与按键统一走 app_menu_intercom_toggle(), 输入方式解耦。
 * ============================================================ */
#define INTERCOM_TEXT_ON   "请关闭"     /* 对讲已开启时显示(点击可关闭) */
#define INTERCOM_TEXT_OFF  "请开启"     /* 对讲关闭时显示(点击可开启) */

/** @brief 对讲文本显示更新 (只做显示, 不改状态/不发命令) */
static void intercom_text_update(void)
{
    hmi_page_two_point_page_widgets_t *w = &g_widgets_two_point_page;
    if (w->ui_ear_switch != NULL) {
        app_ui_optimize_label_set_text_if_changed(w->ui_ear_switch,
                          (s_intercom_on != 0U) ? INTERCOM_TEXT_ON : INTERCOM_TEXT_OFF);
    }
}

/** @brief 对讲开关控制 (底层命令, 复用 hmi_on_switch_2_changed 声明) */
void hmi_on_switch_2_changed(sv_bool_t on)
{
    sv_bluetooth_cmd_cfg_t cmd;
    (void)memset(&cmd, 0, sizeof(cmd));
    cmd.cmd_type = (on != SV_FALSE) ? SV_BT_CMD_INTERCOM_START : SV_BT_CMD_INTERCOM_STOP;
    SV_LOG_INFO("[MENU_UI] intercom cmd=%u", (unsigned int)cmd.cmd_type);
    (void)sv_server_bluetooth_send_cmd(&cmd);
}

/** @brief 对讲状态重置 (进入 ear_ctr 界面时调用: 默认关闭 + 显示"请开启") */
static void intercom_state_reset(void)
{
    s_intercom_on = 0U;              /* 系统重启后静态初值也是 0, 保持一致 */
    intercom_text_update();
    SV_LOG_INFO("[MENU_UI] intercom reset -> OFF");
}

/** @brief 对讲切换统一接口 (触摸/按键共用: 状态取反 → 文本更新 → 命令下发) */
void app_menu_intercom_toggle(void)
{
    s_intercom_on = (s_intercom_on != 0U) ? 0U : 1U;
    intercom_text_update();
    hmi_on_switch_2_changed((s_intercom_on != 0U) ? SV_TRUE : SV_FALSE);
    SV_LOG_INFO("[MENU_UI] intercom toggle -> %s",
                (s_intercom_on != 0U) ? "ON" : "OFF");
}

void app_menu_toggle(void)
{
    /* TODO: 菜单开关 */
}

void hmi_menu_tab_prev(void)
{
    /* TODO: 上一个菜单 tab */
}

void hmi_menu_focus_render(void)
{
    /* TODO: 渲染当前焦点 */
}

void hmi_menu_focus_move(int32_t dir)
{
    (void)dir;
    /* TODO: 移动焦点 */
}

void hmi_menu_ok(void)
{
    /* TODO: 菜单 OK 动作 */
}
