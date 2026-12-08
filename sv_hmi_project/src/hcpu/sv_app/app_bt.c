/**
 * @file app_bt.c
 * @brief 经典蓝牙应用 — 蓝牙启动 + 事件分发 + 数据缓存
 * @note 调用链: App → Server → BSP → HAL
 *       本文件不依赖 sv_server_bluetooth.c 内部实现, 仅用其公开接口与
 *       sv_common 已有的事件类型。
 *
 * BLE 投屏相关逻辑已拆分到:
 *   - app_ble.c      : BLE 投屏链路、协议回调、控制与上报任务
 *   - app_ble_nv.c   : BLE 投屏数据组装(攒帧) + LVGL 上屏
 */

/* ======================================================================
 * 包含头文件
 * ====================================================================== */
#include "app_bt.h"
#include "app_ble.h"        /* BLE 状态事件转交 BLE 模块 */
#include "common_typedefs.h"
#include "common_log.h"
#include "sv_os.h"
#include "custom/app_menu_page.h"
#include "custom/app_main_page.h"        /* 事件转交 HMI 数据层(数据由上层维护) */

/* ======================================================================
 * 蓝牙数据缓存池 (App 层维护)
 *   事件在 app_bt_event_callback 里直接赋值到本缓存池:
 *     - 列表类(扫描/PBAP/配对): 逐条追加到对应数组, 并累加该列表的 count
 *     - 单条类: 直接覆盖对应字段
 *   列表有效性: 由各列表自身的 count 表示有效条数
 * ====================================================================== */

/** @brief 蓝牙数据缓存池 (约十几KB, 常驻.bss; 严禁放任务栈上) */
static sv_bluetooth_data_t s_bt_data_pool;

/* ======================================================================
 * 私有函数: 事件回调 (解码 sever_common_bluetooth.h 已有事件类型)
 * ====================================================================== */

/**
 * @brief 蓝牙事件回调 — 由 Server 层上报 (init 时经 cfg.event_cb 注册)
 * @param event 单条事件数据指针 (底层上下文执行, 指针仅在本次回调内有效)
 * @note 只做"赋值到缓存池 + 日志 + 转发", 不做耗时/阻塞操作;
 *       数据本体由本层缓存池维护, HMI 层只更新显示缓存
 * @note 列表类事件(扫描/PBAP/配对)为逐条上报, 本回调逐条追加到缓存池数组
 */
static void app_bt_event_callback(sv_bluetooth_event_data_t *event)
{
    if (event == NULL) {
        return;
    }

    /* 单个事件的处理: 需要落缓存池的赋值(列表类逐条追加并填 count, 单条类直接覆盖),
       其余仅打日志 —— 每个事件只在本 switch 里出现一次, 便于新增事件时一处改完 */
    switch (event->event) {
    case SV_BT_EVENT_READY:
        SV_LOG_INFO("APP_BT: READY");
        break;

    case SV_BT_EVENT_DATA_RECEIVED:
        SV_LOG_INFO("APP_BT: DATA len=%u",
                    (unsigned int)event->data.data.len);
        break;

    /* ---- 连接/断开(单条类: 直接覆盖) ---- */
    case SV_BT_EVENT_CONNECT_PHONE:
        s_bt_data_pool.phone_conn = event->data.phone_conn;
        SV_LOG_INFO("APP_BT: CONNECT_PHONE status=%u valid=%u",
                    (unsigned int)event->data.phone_conn.status,
                    (unsigned int)event->data.phone_conn.is_valid);
        break;

    case SV_BT_EVENT_DISCONN_PHONE:
        s_bt_data_pool.phone_conn = event->data.phone_conn;
        SV_LOG_INFO("APP_BT: DISCONN_PHONE status=%u valid=%u",
                    (unsigned int)event->data.phone_conn.status,
                    (unsigned int)event->data.phone_conn.is_valid);
        break;

    case SV_BT_EVENT_CONNECT_EAR1:
        s_bt_data_pool.ear1_conn = event->data.ear1_conn;
        SV_LOG_INFO("APP_BT: CONNECT_EAR1 status=%u valid=%u",
                    (unsigned int)event->data.ear1_conn.status,
                    (unsigned int)event->data.ear1_conn.is_valid);
        break;

    case SV_BT_EVENT_DISCONN_EAR1:
        s_bt_data_pool.ear1_conn = event->data.ear1_conn;
        SV_LOG_INFO("APP_BT: DISCONN_EAR1 status=%u valid=%u",
                    (unsigned int)event->data.ear1_conn.status,
                    (unsigned int)event->data.ear1_conn.is_valid);
        break;

    case SV_BT_EVENT_CONNECT_EAR2:
        s_bt_data_pool.ear2_conn = event->data.ear2_conn;
        SV_LOG_INFO("APP_BT: CONNECT_EAR2 status=%u valid=%u",
                    (unsigned int)event->data.ear2_conn.status,
                    (unsigned int)event->data.ear2_conn.is_valid);
        break;

    case SV_BT_EVENT_DISCONN_EAR2:
        s_bt_data_pool.ear2_conn = event->data.ear2_conn;
        SV_LOG_INFO("APP_BT: DISCONN_EAR2 status=%u valid=%u",
                    (unsigned int)event->data.ear2_conn.status,
                    (unsigned int)event->data.ear2_conn.is_valid);
        break;

    /* ---- BLE 连接状态(上行数据通道) ---- */
    case SV_BT_EVENT_BLE_STATE:
        s_bt_data_pool.ble_state = event->data.ble_state;
        SV_LOG_INFO("APP_BT: BLE_STATE state=%u valid=%u mtu=%u (0=空闲 1=广播中 2=已连接 3=错误)",
                    (unsigned int)event->data.ble_state.state,
                    (unsigned int)event->data.ble_state.is_valid,
                    (unsigned int)event->data.ble_state.mtu);
        app_ble_on_state_event(&event->data.ble_state);
        break;

    /* ---- 扫描(列表类: 逐条追加) ---- */
    case SV_BT_EVENT_SCAN_RESULT:
        if (s_bt_data_pool.scan.count < (sv_uint16_t)SV_BT_SCAN_RESULT_MAX) {
            s_bt_data_pool.scan.data[s_bt_data_pool.scan.count] = event->data.scan;
            s_bt_data_pool.scan.count++;
        }
        /* 逐条上报: 本回调只打印单条, 列表累积由 HMI 数据层维护 */
        SV_LOG_INFO("APP_BT: SCAN mac=%s name=%s rssi=%d",
                    event->data.scan.mac,
                    event->data.scan.name,
                    (int)event->data.scan.rssi);
        break;

    /* ---- PBAP 电话本/通话记录/通道状态 ---- */
    case SV_BT_EVENT_PBAP_PHONEBOOK:
        if (s_bt_data_pool.call_book.count < (sv_uint16_t)SV_BT_PBAP_ENTRY_MAX) {
            s_bt_data_pool.call_book.data[s_bt_data_pool.call_book.count] = event->data.call_book;
            s_bt_data_pool.call_book.count++;
        }
        /* 逐条上报: 只打印单条, 列表累积由 HMI 数据层维护 */
        SV_LOG_INFO("APP_BT: PBAP_PHONEBOOK number=%s name=%s invalid=%d",
                    event->data.call_book.number,
                    event->data.call_book.name,
                    (int)event->data.call_book.is_invalid);
        break;

    case SV_BT_EVENT_PBAP_CALLLOG:
        if (s_bt_data_pool.call_record.count < (sv_uint16_t)SV_BT_PBAP_ENTRY_MAX) {
            s_bt_data_pool.call_record.data[s_bt_data_pool.call_record.count] = event->data.call_record;
            s_bt_data_pool.call_record.count++;
        }
        /* 逐条上报: 只打印单条, 列表累积由 HMI 数据层维护 */
        SV_LOG_INFO("APP_BT: PBAP_CALLLOG number=%s name=%s time=%s invalid=%d",
                    event->data.call_record.number,
                    event->data.call_record.name,
                    event->data.call_record.time,
                    (int)event->data.call_record.is_invalid);
        break;

    case SV_BT_EVENT_PBAP_STAT:
        s_bt_data_pool.pbap_stat = event->data.pbap_stat;
        SV_LOG_INFO("APP_BT: PBAP_STAT connected=%u valid=%u",
                    (unsigned int)event->data.pbap_stat.connected,
                    (unsigned int)event->data.pbap_stat.is_valid);
        break;

    /* ---- 配对信息(列表类: 逐条追加) ---- */
    case SV_BT_EVENT_QUERY_PAIR:
        if (s_bt_data_pool.pair_list.count < (sv_uint16_t)SV_BT_PAIRED_DEV_MAX) {
            s_bt_data_pool.pair_list.data[s_bt_data_pool.pair_list.count] = event->data.pair_list;
            s_bt_data_pool.pair_list.count++;
        }
        /* 逐条上报: 只打印单条, 列表累积由 HMI 数据层维护 */
        SV_LOG_INFO("APP_BT: QUERY_PAIR mac=%s name=%s valid=%u",
                    event->data.pair_list.mac,
                    event->data.pair_list.name,
                    (unsigned int)event->data.pair_list.is_valid);
        break;

    case SV_BT_EVENT_DELETE_PAIR:
        s_bt_data_pool.pair_del = event->data.pair_del;
        SV_LOG_INFO("APP_BT: DELETE_PAIR result=%u valid=%u",
                    (unsigned int)event->data.pair_del.result,
                    (unsigned int)event->data.pair_del.is_valid);
        break;

    case SV_BT_EVENT_DELETE_PAIR_DEV:
        s_bt_data_pool.pair_del = event->data.pair_del;
        SV_LOG_INFO("APP_BT: DELETE_PAIR_DEV result=%u valid=%u",
                    (unsigned int)event->data.pair_del.result,
                    (unsigned int)event->data.pair_del.is_valid);
        break;

    /* ---- 配对信息列表(无数据字段, 仅日志) ---- */
    case SV_BT_EVENT_PLIST_INFO:
        SV_LOG_INFO("APP_BT: PLIST_INFO");
        break;

    case SV_BT_EVENT_DELETE_PLIST:
        SV_LOG_INFO("APP_BT: DELETE_PLIST");
        break;

    case SV_BT_EVENT_DELETE_PLIST_MAC:
        SV_LOG_INFO("APP_BT: DELETE_PLIST_MAC");
        break;

    /* ---- 命令执行完成 ---- */
    case SV_BT_EVENT_CMD_DONE:
        s_bt_data_pool.cmd_done = event->data.cmd_done;
        SV_LOG_INFO("APP_BT: CMD_DONE type=%d rtn=%d",
                    (int)event->data.cmd_done.cmd_type,
                    (int)event->data.cmd_done.rtn_code);
        break;

    /* ---- 媒体控制 ---- */
    case SV_BT_EVENT_MEDIA_PREV:
        SV_LOG_INFO("APP_BT: MEDIA_PREV");
        break;

    case SV_BT_EVENT_MEDIA_NEXT:
        SV_LOG_INFO("APP_BT: MEDIA_NEXT");
        break;

    case SV_BT_EVENT_MEDIA_STATUS:
        s_bt_data_pool.media_status = event->data.media_status;
        SV_LOG_INFO("APP_BT: MEDIA_STATUS status=%u (0=停止 1=播放 2=暂停)",
                    (unsigned int)event->data.media_status.status);
        break;

    /* ---- 歌词/音乐信息 ---- */
    case SV_BT_EVENT_LYRICS:
        s_bt_data_pool.lyrics = event->data.lyrics;
        SV_LOG_INFO("APP_BT: LYRICS song_len=%u singer_len=%u total_time=%u cur_time=%u",
                    (unsigned int)event->data.lyrics.song_len,
                    (unsigned int)event->data.lyrics.singer_len,
                    (unsigned int)event->data.lyrics.total_time,
                    (unsigned int)event->data.lyrics.cur_time);
        break;

    /* ---- 本地信息 ---- */
    case SV_BT_EVENT_LOCAL_NAME:
        s_bt_data_pool.local_name = event->data.local_name;
        SV_LOG_INFO("APP_BT: LOCAL_NAME name=%s valid=%u",
                    event->data.local_name.name,
                    (unsigned int)event->data.local_name.is_valid);
        break;

    case SV_BT_EVENT_LOCAL_MAC:
        s_bt_data_pool.local_mac = event->data.local_mac;
        SV_LOG_INFO("APP_BT: LOCAL_MAC %02X:%02X:%02X:%02X:%02X:%02X valid=%u",
                    event->data.local_mac.mac[0],
                    event->data.local_mac.mac[1],
                    event->data.local_mac.mac[2],
                    event->data.local_mac.mac[3],
                    event->data.local_mac.mac[4],
                    event->data.local_mac.mac[5],
                    (unsigned int)event->data.local_mac.is_valid);
        break;

    default:
        /* 无数据字段/未枚举的事件: 仅提示 */
        SV_LOG_INFO("APP_BT: unknown event=%d", (int)event->event);
        break;
    }

    /* 事件转交 HMI 数据层: 更新显示缓存(数据本体由本层缓存池维护) */
    sv_hmi_var_on_bt_event(event);
}

/* ======================================================================
 * 公共函数: 初始化
 * ====================================================================== */

void app_bt_init(void)
{
    const sv_server_bluetooth_default_cfg_t *def_cfg;
    sv_server_bluetooth_default_cfg_t cfg;

    def_cfg = sv_server_bluetooth_get_default_cfg();
    if (def_cfg == NULL) {
        SV_LOG_INFO("APP_BT: get default cfg failed");
        return;
    }

    cfg = *def_cfg;
    cfg.event_cb = app_bt_event_callback;

    if (sv_server_bluetooth_init(&cfg) != SV_BT_OK) {
        SV_LOG_INFO("APP_BT: server init failed");
    } else {
        SV_LOG_INFO("APP_BT: initialized");
    }
}

const sv_bt_event_lyrics_t *app_bt_get_lyrics(void)
{
    return &s_bt_data_pool.lyrics;
}

const sv_bt_event_scan_item_t *app_bt_get_scan(void)
{
    return &s_bt_data_pool.scan;
}

const sv_bt_event_call_book_item_t *app_bt_get_phonebook(void)
{
    return &s_bt_data_pool.call_book;
}

const sv_bt_event_call_record_item_t *app_bt_get_callrecord(void)
{
    return &s_bt_data_pool.call_record;
}

sv_uint8_t app_bt_get_ear1_connected(void)
{
    return (s_bt_data_pool.ear1_conn.is_valid != 0U &&
            s_bt_data_pool.ear1_conn.status != 0U) ? 1U : 0U;
}

