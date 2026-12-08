/**
 ******************************************************************************
 * @file   app_bt_event.h
 * @brief  HCPU 侧 BT 事件接口 — BT 协议栈直接在 HCPU 运行, 不经过 LCPU/IPC
 ******************************************************************************
*/
#ifndef __APP_BT_EVENT_H__
#define __APP_BT_EVENT_H__

#include "common_typedefs.h"
#include "sever_common_bluetooth.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 设备名最大长度 */
#define SV_BT_SCAN_NAME_MAX     31

/**
 * @brief BT 扫描结果
 */
typedef struct __attribute__((packed)) {
    sv_uint8_t  addr[6];                    /**< BD Address (6 字节 MAC)        */
    sv_uint8_t  addr_type;                  /**< 地址类型 (经典 BT 保留为 0)     */
    sv_int8_t   rssi;                       /**< 信号强度 (dBm, -127~+20)       */
    sv_uint8_t  name_len;                   /**< 设备名长度 (0~31, 不含 \0)     */
    sv_uint8_t  name[SV_BT_SCAN_NAME_MAX];  /**< 设备名 (最多 31 字节)          */
} sv_bt_scan_result_t;

/**
 * @brief 开始 BT 扫描
 * @note  由 UI 调用, 直接在 HCPU 调用 bt_interface_start_inquiry()
 */
void sv_bt_send_scan_start(void);

/**
 * @brief 停止 BT 扫描
 */
void sv_bt_send_scan_stop(void);

/**
 * @brief 初始化 BT 事件模块
 * @note  打开经典蓝牙并注册 notify 回调, 无 IPC / 无独立线程
 */
void sv_bt_event_init(void);

#ifdef CFG_AV_SHARING
/**
 * @brief 通话挂断(SCO 断开)后恢复 A2DP 转发
 * @note  由 HFP SCO 断开事件调用, 主动重启双 SNK 转发泵, 见 app_bt_event.c
 */
void sv_bt_a2dp_relay_resume_after_call(void);
#endif

#ifdef __cplusplus
}
#endif

#endif /* __APP_BT_EVENT_H__ */
