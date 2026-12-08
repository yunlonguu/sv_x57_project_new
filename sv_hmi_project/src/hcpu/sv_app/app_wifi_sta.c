/**
 ******************************************************************************
 * @file   app_wifi_sta.c
 * @brief  WiFi STA 模式对接实现
 *
 * 参考 app_wifi_p2p_ap.c 的对接方式，统一走 SDK 原厂 rt_wlan_* 接口。
 * 三模式 (STA/AP/P2P) 互斥：启动 STA 前先停掉 AP 与 P2P。
 ******************************************************************************
 */
#include <rtthread.h>
#include <string.h>
#include <wlan_mgnt.h>
#include <lwip/ip_addr.h>
#include <netdev.h>

#include "app_wifi_sta.h"
#include "app_wifi_ap.h"
#include "app_wifi_p2p_ap.h"

static rt_uint8_t s_sta_inited = 0U;

/*
 * 产品开机先起 P2P/AP，lwIP/netdev 会把 AP 网卡(w0)设为默认。
 * 切到 STA 后 AP 网卡变为 LINK_DOWN 但仍占着默认网卡，ping 会走错网卡
 * （日志: "ping: network interface device(w0) status error"）。
 * STA 拿到 DHCP 地址后，把默认网卡切到 STA 实际使用的那个。
 */
static rt_bool_t wifi_sta_try_set_default_netdev(void)
{
    struct netdev *dev;

    if (netdev_default == RT_NULL) {
        return RT_FALSE;
    }

    dev = netdev_get_first_by_flags(NETDEV_FLAG_LINK_UP);
    if ((dev != RT_NULL) && (dev->ip_addr.addr != 0U)) {
        if (netdev_default != dev) {
            netdev_set_default(dev);
            rt_kprintf("[WIFI_STA] default netdev -> %s\r\n", dev->name);
        }
        return RT_TRUE;
    }

    return RT_FALSE;
}

static void wifi_sta_usage(void)
{
    rt_kprintf("usage:\r\n");
    rt_kprintf("  wifi_sta connect <ssid> [password]\r\n");
    rt_kprintf("  wifi_sta stop\r\n");
    rt_kprintf("  wifi_sta status\r\n");
}

int app_wifi_sta_connect(const char *ssid, const char *password)
{
    rt_err_t ret;
    int i;

    if ((ssid == RT_NULL) || (ssid[0] == '\0')) {
        rt_kprintf("[WIFI_STA] ssid is empty\r\n");
        return -1;
    }

    /* 三模式互斥：先停掉 AP 和 P2P */
    app_wifi_ap_stop();
    app_wifi_p2p_ap_deinit();

    ret = rt_wlan_set_mode(RT_WLAN_DEVICE_STA_NAME, RT_WLAN_STATION);
    if (ret != RT_EOK) {
        rt_kprintf("[WIFI_STA] set mode failed: %d\r\n", (int)ret);
        return -1;
    }

    /* 先置位，便于切换模式时能取消正在进行的连接 */
    s_sta_inited = 1U;

    rt_kprintf("[WIFI_STA] connecting: ssid=\"%s\"\r\n", ssid);
    ret = rt_wlan_connect(ssid, (password != RT_NULL) ? password : "");
    if (ret != RT_EOK) {
        rt_kprintf("[WIFI_STA] connect failed: %d\r\n", (int)ret);
        s_sta_inited = 0U;
        return -1;
    }

    rt_kprintf("[WIFI_STA] connected: ssid=\"%s\"\r\n", ssid);

    /* 等 DHCP 完成（最多 10s）后把默认网卡切到 STA，否则 ping 仍走 AP 的 w0 */
    for (i = 0; i < 100; i++) {
        if (wifi_sta_try_set_default_netdev()) {
            break;
        }
        rt_thread_mdelay(100);
    }
    if (i >= 100) {
        rt_kprintf("[WIFI_STA] warning: STA netdev got no ip yet\r\n");
    }

    return 0;
}

void app_wifi_sta_stop(void)
{
    if (s_sta_inited == 0U) {
        return;
    }

    if (rt_wlan_is_connected()) {
        (void)rt_wlan_disconnect();
    }
    s_sta_inited = 0U;
    rt_kprintf("[WIFI_STA] stopped\r\n");
}

static int app_wifi_sta_cmd(int argc, char **argv)
{
    if (argc < 2) {
        wifi_sta_usage();
        return 0;
    }

    if (strcmp(argv[1], "status") == 0) {
        rt_kprintf("[WIFI_STA] inited=%d connected=%d\r\n",
                   (int)s_sta_inited, (int)rt_wlan_is_connected());
        return 0;
    }

    if (strcmp(argv[1], "stop") == 0) {
        app_wifi_sta_stop();
        return 0;
    }

    if (strcmp(argv[1], "connect") == 0) {
        if (argc < 3) {
            wifi_sta_usage();
            return -1;
        }
        return (app_wifi_sta_connect(argv[2], (argc >= 4) ? argv[3] : RT_NULL) == 0) ? 0 : -1;
    }

    wifi_sta_usage();
    return -1;
}
MSH_CMD_EXPORT_ALIAS(app_wifi_sta_cmd, wifi_sta, WiFi STA: connect/stop/status);
