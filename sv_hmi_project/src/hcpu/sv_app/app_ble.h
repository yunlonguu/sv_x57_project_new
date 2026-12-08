#ifndef APP_BLE_H
#define APP_BLE_H

#include "common_typedefs.h"
#include "common_bluetooth.h"

#ifdef __cplusplus
extern "C" {
#endif

#define EXTERN_APP_BLE extern

/**
 * @brief 初始化 BLE 投屏 App
 * @note 依赖 app_bt_init() 已完成 Bluetooth Server 初始化
 */
EXTERN_APP_BLE void app_ble_init(void);

/**
 * @brief BLE 连接状态事件转交 BLE 模块
 * @param[in] state BLE 状态事件数据
 * @note 由 app_bt.c 的事件回调调用，避免经典 BT 模块直接依赖 BLE 协议细节
 */
EXTERN_APP_BLE void app_ble_on_state_event(const sv_bt_event_ble_state_t *state);

/**
 * @brief 获取 BLE 连接状态缓存 (只读)
 * @return BLE 状态指针; 未收到事件时内容全 0
 */
EXTERN_APP_BLE const sv_bt_event_ble_state_t *app_ble_get_state(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_BLE_H */
