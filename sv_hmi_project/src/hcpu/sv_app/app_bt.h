#ifndef APP_BT_H
#define APP_BT_H

#include "common_typedefs.h"
#include "sv_server_bluetooth.h"

#ifdef __cplusplus
extern "C" {
#endif

#define EXTERN_APP_BT extern

/**
 * @brief 初始化蓝牙 App
 * @details 获取 Server 层默认配置, 注册事件回调, 调 sv_server_bluetooth_init()
 *          蓝牙的事件由 callback 异步上报, 应用只需本函数完成启动。
 */
EXTERN_APP_BT void app_bt_init(void);

/**
 * @brief 获取最新音乐信息/歌词缓存 (只读)
 * @return 指向内部缓存的只读指针; 未收到事件时内容全 0
 * @note  UI 层在 LVGL 线程读取并显示; 数据由 app_bt 事件回调异步更新
 */
EXTERN_APP_BT const sv_bt_event_lyrics_t *app_bt_get_lyrics(void);

/** @brief 获取扫描结果缓存 (只读) */
EXTERN_APP_BT const sv_bt_event_scan_item_t *app_bt_get_scan(void);

/** @brief 获取电话本缓存 (只读) */
EXTERN_APP_BT const sv_bt_event_call_book_item_t *app_bt_get_phonebook(void);

/** @brief 获取通话记录缓存 (只读) */
EXTERN_APP_BT const sv_bt_event_call_record_item_t *app_bt_get_callrecord(void);

/** @brief 获取耳机1连接状态: 1=已连接, 0=未连接 */
EXTERN_APP_BT sv_uint8_t app_bt_get_ear1_connected(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_BT_H */
