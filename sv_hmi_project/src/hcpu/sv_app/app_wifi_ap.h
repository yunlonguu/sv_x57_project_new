/**
 ******************************************************************************
 * @file   app_wifi_ap.h
 * @brief  WiFi SoftAP 模式对接 (参考 app_wifi_p2p_ap.c 的框架)
 *
 * 功能：
 *   - rt_wlan_set_mode(wlan1, RT_WLAN_AP)
 *   - rt_wlan_start_ap(ssid, password) 开热点
 *   - MSH 命令 wifi_ap start/stop/status
 *
 * 三模式互斥：启动 AP 前会自动停止 STA 和 P2P。
 ******************************************************************************
 */
#ifndef __APP_WIFI_AP_H__
#define __APP_WIFI_AP_H__

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 启动 SoftAP（内部会先停止 STA/P2P）
 * @param ssid     AP SSID
 * @param password 密码；开放网络传 RT_NULL 或空串
 * @return 0 成功，<0 失败
 */
int app_wifi_ap_start(const char *ssid, const char *password);

/**
 * @brief 停止 SoftAP（未启动时为空操作）
 */
void app_wifi_ap_stop(void);

#ifdef __cplusplus
}
#endif

#endif /* __APP_WIFI_AP_H__ */
