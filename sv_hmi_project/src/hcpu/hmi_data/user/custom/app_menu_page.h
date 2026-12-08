/**
 * @file app_menu_page.h
 * @brief 菜单页面：菜单枚举 / 共享状态 / 触摸回调 / 菜单控制函数
 *
 * 菜单相关的类型与 extern 统一归在本头文件（原散落在 var/hmi_var.h）。
 * 数据本体仍在 var/hmi_var.c，本模块只做控件操作与焦点导航。
 */
#ifndef APP_MENU_PAGE_H
#define APP_MENU_PAGE_H

#include <stdint.h>
#include "hmi_var.h"
#include "common_typedefs.h"
#include "common_bluetooth.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================
 * 菜单 / 焦点枚举
 * ============================================================ */
typedef enum {
    HMI_CONTAINER_DASHBOARD    = 0,
    HMI_CONTAINER_SCAN_LIST    = 1,
    HMI_CONTAINER_CALL_RECORD  = 2,
    HMI_CONTAINER_PHONE_BOOK   = 3,
    HMI_CONTAINER_MUSIC        = 4,
    HMI_CONTAINER_PAIR_INFO    = 5,
    HMI_CONTAINER_INTERCOM     = 6,
    HMI_CONTAINER_COUNT        = 7,
} hmi_container_t;

typedef enum {
    HMI_FOCUS_TAB  = 0,
    HMI_FOCUS_ITEM = 1,
} hmi_focus_kind_t;

typedef enum {
    HMI_MENU_TAB_SCAN        = 0,
    HMI_MENU_TAB_CALL_RECORD,
    HMI_MENU_TAB_PHONE_BOOK,
    HMI_MENU_TAB_MUSIC,
    HMI_MENU_TAB_PAIR,
    HMI_MENU_TAB_EARPHONE,
    HMI_MENU_TAB_MAX
} hmi_menu_tab_t;

typedef enum {
    HMI_SCAN_ITEM_START = 0,
    HMI_SCAN_ITEM_DEV0,
    HMI_SCAN_ITEM_DEV1,
    HMI_SCAN_ITEM_DEV2,
    HMI_SCAN_ITEM_DEV3,
    HMI_SCAN_ITEM_PREV,
    HMI_SCAN_ITEM_NEXT,
    HMI_SCAN_ITEM_MAX
} hmi_scan_item_t;

typedef enum {
    HMI_CR_ITEM_START = 0,
    HMI_CR_ITEM_REC0,
    HMI_CR_ITEM_REC1,
    HMI_CR_ITEM_REC2,
    HMI_CR_ITEM_REC3,
    HMI_CR_ITEM_PREV,
    HMI_CR_ITEM_NEXT,
    HMI_CR_ITEM_MAX
} hmi_cr_item_t;

typedef enum {
    HMI_PB_ITEM_START = 0,
    HMI_PB_ITEM_CONTACT0,
    HMI_PB_ITEM_CONTACT1,
    HMI_PB_ITEM_CONTACT2,
    HMI_PB_ITEM_CONTACT3,
    HMI_PB_ITEM_PREV,
    HMI_PB_ITEM_NEXT,
    HMI_PB_ITEM_MAX
} hmi_pb_item_t;

typedef enum {
    HMI_MUSIC_ITEM_PREV = 0,
    HMI_MUSIC_ITEM_PLAY,
    HMI_MUSIC_ITEM_NEXT,
    HMI_MUSIC_ITEM_MAX
} hmi_music_item_t;

typedef enum {
    HMI_PAIR_ITEM_START = 0,
    HMI_PAIR_ITEM_DEV0,
    HMI_PAIR_ITEM_DEV1,
    HMI_PAIR_ITEM_DEV2,
    HMI_PAIR_ITEM_DEV3,
    HMI_PAIR_ITEM_QUERY,
    HMI_PAIR_ITEM_CLEAR,
    HMI_PAIR_ITEM_MAX
} hmi_pair_item_t;

typedef enum {
    HMI_EAR_ITEM_SWITCH = 0,
    HMI_EAR_ITEM_MAX
} hmi_ear_item_t;

/* ============================================================
 * 菜单共享状态 (数据层定义, 控制层 extern)
 * ============================================================ */
extern sv_bool_t g_bt_menu_mode;
extern sv_bool_t g_bt_device_mode;
extern sv_bool_t g_music_playing;

/* 蓝牙事件入口 (app_bt.c 转发, 实现在本模块) */
void sv_hmi_var_on_bt_event(sv_bluetooth_event_data_t *event);

extern hmi_focus_kind_t s_focus_kind;
extern hmi_menu_tab_t   s_focus_tab;
extern hmi_scan_item_t  s_focus_item;
extern sv_bool_t s_scan_running;
extern sv_uint8_t s_cached_media_status;

#define HMI_SCAN_MAX_DEV    16U
#define HMI_PB_MAX_ENTRIES  32U
#define HMI_PAIR_MAX        4U

extern char              s_scan_names[HMI_SCAN_MAX_DEV][32];
extern sv_bt_dev_role_t  s_scan_roles[HMI_SCAN_MAX_DEV];
extern sv_uint8_t        s_scan_macs[HMI_SCAN_MAX_DEV][6];
extern sv_uint32_t       s_scan_total;
extern sv_uint32_t       s_scan_page;
extern char              s_pb_names[HMI_PB_MAX_ENTRIES][SV_BT_PBAP_FIELD_MAX_LEN];
extern char              s_pb_numbers[HMI_PB_MAX_ENTRIES][SV_BT_PBAP_FIELD_MAX_LEN];
extern sv_uint32_t       s_pb_total;
extern sv_uint32_t       s_pb_page;
extern char              s_cr_names[HMI_PB_MAX_ENTRIES][SV_BT_PBAP_FIELD_MAX_LEN];
extern char              s_cr_numbers[HMI_PB_MAX_ENTRIES][SV_BT_PBAP_FIELD_MAX_LEN];
extern char              s_cr_times[HMI_PB_MAX_ENTRIES][SV_BT_PBAP_FIELD_MAX_LEN];
extern sv_uint32_t       s_cr_total;
extern sv_uint32_t       s_cr_page;
extern char              s_pair_names[HMI_PAIR_MAX][COMMON_BT_NAME_MAX_LEN];
extern sv_uint32_t       s_pair_total;

/* ============================================================
 * 蓝牙事件累积器 (菜单清 count 用)
 * ============================================================ */
typedef struct {
    sv_bluetooth_event_type_t event;
    sv_bluetooth_data_t       data;
} hmi_bt_event_t;

extern hmi_bt_event_t s_bt_event;

/* ============================================================
 * 触摸 / 菜单回调 (page1.c 绑定 LVGL 事件)
 * ============================================================ */
void hmi_on_button_18_clicked(void);
void hmi_on_scan_label_clicked(sv_uint32_t idx);
void hmi_scan_page_prev(void);
void hmi_scan_page_next(void);
void hmi_phonebook_page_prev(void);
void hmi_phonebook_page_next(void);
void hmi_callrecord_page_prev(void);
void hmi_callrecord_page_next(void);
void hmi_callrecord_dial(sv_uint32_t page_idx);
void hmi_phonebook_dial(sv_uint32_t page_idx);
void hmi_music_control(sv_uint32_t cmd_type);
void hmi_on_button_17_clicked(void);
void hmi_on_button_21_clicked(void);
void hmi_on_button_22_clicked(void);
void hmi_on_switch_2_changed(sv_bool_t on);
void hmi_on_switch_1_on(void);
void hmi_on_switch_1_off(void);
void hmi_on_bt_scan_start(void);

/* ============================================================
 * 列表刷新函数 (数据层实现, 菜单/主界面按缓存变化调用)
 * ============================================================ */
void hmi_update_scan_labels(void);
void hmi_update_callrecord(void);
void hmi_update_phonebook(void);
void hmi_update_music_info(void);
void hmi_update_pair_info(void);
void hmi_update_bt_conn_icons(void);
void hmi_reset_scan_labels(void);
void hmi_scan_page_refresh(void);
void hmi_phonebook_page_refresh(void);
void hmi_callrecord_page_refresh(void);
void hmi_pair_info_page_refresh(void);

/* ============================================================
 * 子界面事件与跳转 (事件触发与页面跳转分离)
 *   触摸回调 / 按键 handler → app_menu_ui_req(evt) → app_menu_ui_loop()
 *   后续触摸改按键: 只需换事件来源, 跳转逻辑不用改。
 * ============================================================ */
typedef enum {
    APP_MENU_UI_EVT_NONE = 0,
    APP_MENU_UI_EVT_MAIN_TO_SETTING,       /* mai_car → seting_ctr */

    /* 设置界面 5 个选项 → 对应子界面 (统一交互) */
    APP_MENU_UI_EVT_GOTO_SCAN,             /* seting_scan_tile      → scan_ctr */
    APP_MENU_UI_EVT_GOTO_PHONE,            /* seting_phone_tile     → phone_ctr */
    APP_MENU_UI_EVT_GOTO_PHONE_HIS,        /* seting_phone_his_tile → phone_hist_ctr */
    APP_MENU_UI_EVT_GOTO_MUSIC,            /* seting_musc_tile      → musc_ctr */
    APP_MENU_UI_EVT_GOTO_EAR,              /* seting_ear_tile       → ear_ctr */

    APP_MENU_UI_EVT_BACK,                  /* 返回设置界面 (统一返回路径) */

    /* two_point_time_text: 进入/退出菜单的统一入口 (按当前子页分发) */
    APP_MENU_UI_EVT_TIME_TEXT_CLICK,

    /* mai_car: 界面轮询切换 (与长按上键共用 custom_page_cycle_next) */
    APP_MENU_UI_EVT_PAGE_CYCLE,

    /* 主界面左右按钮 (MUSIC页=播放/停止) */
    APP_MENU_UI_EVT_LEFT_CAR_CLICK,        /* MUSIC页=播放 */
    APP_MENU_UI_EVT_RIGHT_CAR_CLICK,       /* MUSIC页=停止播放 */

    /* scan_ctr 扫描控制 (two_point_left_led=开始 / two_point_right_led=停止) */
    APP_MENU_UI_EVT_SCAN_START,
    APP_MENU_UI_EVT_SCAN_STOP,

    /* scan_ctr 内部动作 */
    APP_MENU_UI_EVT_SCAN_PREV,             /* scan_behend → 上一页 */
    APP_MENU_UI_EVT_SCAN_NEXT,             /* scan_next   → 下一页 */

    /* scan_ctr 设备点击 → 连接蓝牙设备 (0~4 对应 ui_scan_dev_1~5) */
    APP_MENU_UI_EVT_SCAN_CONNECT_DEV0,
    APP_MENU_UI_EVT_SCAN_CONNECT_DEV1,
    APP_MENU_UI_EVT_SCAN_CONNECT_DEV2,
    APP_MENU_UI_EVT_SCAN_CONNECT_DEV3,
    APP_MENU_UI_EVT_SCAN_CONNECT_DEV4,

    /* 音乐界面 musc_ctr: 上一曲/下一曲 */
    APP_MENU_UI_EVT_MUSIC_PREV,
    APP_MENU_UI_EVT_MUSIC_NEXT,

    /* 对讲界面 ear_switch 点击 (触摸/按键统一事件) */
    APP_MENU_UI_EVT_EAR_SWITCH_CLICK,

    /* 通讯录 / 通话记录: 点击设备拨打电话 (0~4 对应 name_1~5) */
    APP_MENU_UI_EVT_PHONE_DIAL0,
    APP_MENU_UI_EVT_PHONE_DIAL1,
    APP_MENU_UI_EVT_PHONE_DIAL2,
    APP_MENU_UI_EVT_PHONE_DIAL3,
    APP_MENU_UI_EVT_PHONE_DIAL4,
    APP_MENU_UI_EVT_CALL_DIAL0,
    APP_MENU_UI_EVT_CALL_DIAL1,
    APP_MENU_UI_EVT_CALL_DIAL2,
    APP_MENU_UI_EVT_CALL_DIAL3,
    APP_MENU_UI_EVT_CALL_DIAL4,
} app_menu_ui_evt_t;

/** @brief 产生界面事件 (任意线程, 只置标志不碰 LVGL) */
void app_menu_ui_req(app_menu_ui_evt_t evt);

/**
 * @brief 菜单 UI 循环: 消费按键事件 + 刷新扫描列表 (LVGL 线程, custom_loop 每拍调用)
 * @note  仅在菜单打开(sub != NONE)时执行; 未进菜单时不刷新, 不占用绘制预算
 */
void app_menu_ui_loop(void);

/** @brief 给 6 个控件绑定 LVGL 点击回调 (页面 event_create 时调用一次) */
void app_menu_ui_bind_clicks(void);

/**
 * @brief 对讲开关统一逻辑接口 (触摸点击/按键都调用此函数)
 * @note  切换 s_intercom_on 状态 → 更新 ear_switch 文本 → 发 INTERCOM_START/STOP 命令。
 *        进入 ear_ctr 界面时由菜单模块重置为 OFF 并显示"请开启"(系统重启亦为默认)。
 */
void app_menu_intercom_toggle(void);

/* ============================================================
 * 菜单控制函数
 * ============================================================ */
void app_menu_ui_init(void);
void app_menu_toggle(void);
void hmi_menu_tab_prev(void);
void hmi_menu_focus_render(void);
void hmi_menu_focus_move(int32_t dir);
void hmi_menu_ok(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_MENU_PAGE_H */
