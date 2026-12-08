/**
 ******************************************************************************
 * @file   app_wifi_sta.h
 * @brief  WiFi STA 模式对接 (参考 app_wifi_p2p_ap.c 的框架)
 *
 * 功能：
 *   - rt_wlan_set_mode(wlan0, RT_WLAN_STATION)
 *   - rt_wlan_connect(ssid, password) 连接路由器
 *   - MSH 命令 wifi_sta connect/stop/status
 *
 * 三模式互斥：启动 STA 前会自动停止 AP 和 P2P。
 ******************************************************************************
 */
#ifndef __APP_WIFI_STA_H__
#define __APP_WIFI_STA_H__

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 连接指定 AP（内部会先停止 AP/P2P）
 * @param ssid     AP SSID
 * @param password 密码；开放网络传 RT_NULL
 * @return 0 成功，<0 失败
 */
int app_wifi_sta_connect(const char *ssid, const char *password);

/**
 * @brief 断开 STA（未连接时为空操作）
 */
void app_wifi_sta_stop(void);

#ifdef __cplusplus
}
#endif

#endif /* __APP_WIFI_STA_H__ */
