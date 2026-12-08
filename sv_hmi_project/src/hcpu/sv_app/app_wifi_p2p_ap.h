/**
 ******************************************************************************
 * @file   app_wifi_p2p_ap.h
 * @brief  WiFi P2P GO 验证模块 (参考 SDK example/rt_device/wifi/p2p)
 *
 * 本模块按 SDK example 方式验证 AIC8800 P2P GO:
 *   - rt_wlan_set_mode(AP_DEVICE, RT_WLAN_AP)
 *   - rt_wlan_p2p_go_start(ssid, password)
 *   - P2P GO 启动后创建 TCP echo server (端口 8888)
 *
 * 对外只暴露初始化函数; 停止通过内部导出的 msh 命令 `p2p_ap_stop`。
 ******************************************************************************
 */
#ifndef __APP_WIFI_P2P_AP_H__
#define __APP_WIFI_P2P_AP_H__

#ifdef __cplusplus
extern "C" {
#endif

void app_wifi_p2p_ap_init(void);

/**
 * @brief 停止 P2P GO 并关闭 echo server（可由三模式互斥管理层调用）
 */
void app_wifi_p2p_ap_deinit(void);

#ifdef __cplusplus
}
#endif

#endif /* __APP_WIFI_P2P_AP_H__ */
