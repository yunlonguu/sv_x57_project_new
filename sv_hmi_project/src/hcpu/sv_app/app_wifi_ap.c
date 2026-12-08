/**
 ******************************************************************************
 * @file   app_wifi_ap.c
 * @brief  WiFi SoftAP 模式对接实现
 *
 * 参考 app_wifi_p2p_ap.c 的对接方式，统一走 SDK 原厂 rt_wlan_* 接口。
 * 三模式 (STA/AP/P2P) 互斥：启动 AP 前先停掉 STA 与 P2P。
 ******************************************************************************
 */
#include <rtthread.h>
#include <string.h>
#include <wlan_mgnt.h>
#include <errno.h>

#include "app_wifi_ap.h"
#include "app_wifi_sta.h"
#include "app_wifi_p2p_ap.h"
#include "sv_bsp_common_cfg.h"  /* 板级常量宏: TCP 端口统一取 SV_WIFI_SERVER_PORT_CFG */

#ifdef RT_USING_LWIP
#include <lwip/sockets.h>
#endif

/* SoftAP 下的 TCP echo server（调试用，与投屏收流共用同一端口宏，二者不可同时启动） */
#define APP_WIFI_AP_ECHO_PORT      (sv_uint16_t)SV_WIFI_SERVER_PORT_CFG
#define APP_WIFI_AP_ECHO_BUF_SIZE  256U
#define APP_WIFI_AP_ECHO_STACK     4096U
#define APP_WIFI_AP_ECHO_PRIO      20U
#define APP_WIFI_AP_ECHO_TICK      10U

static rt_uint8_t s_ap_inited = 0U;

static rt_thread_t s_echo_thread    = RT_NULL;
static rt_int32_t  s_echo_listen_fd = -1;
static rt_uint8_t  s_echo_stop      = 1U;
static char s_echo_buf[APP_WIFI_AP_ECHO_BUF_SIZE];

static void app_wifi_ap_echo_thread(void *param)
{
#ifdef RT_USING_LWIP
    rt_int32_t server_fd;
    rt_int32_t client_fd;
    struct sockaddr_in server_addr;
    struct sockaddr_in client_addr;
    socklen_t client_addr_len;
    int recv_len;
    int send_len;
    int opt = 1;

    (void)param;

    server_fd = (rt_int32_t)socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        rt_kprintf("[WIFI_AP] echo socket create failed\r\n");
        return;
    }

    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        rt_kprintf("[WIFI_AP] echo setsockopt failed (errno=%d)\r\n", (int)errno);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family      = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port        = htons(APP_WIFI_AP_ECHO_PORT);

    if ((bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) ||
        (listen(server_fd, 1) < 0)) {
        rt_kprintf("[WIFI_AP] echo bind/listen failed (errno=%d)\r\n", (int)errno);
        (void)closesocket(server_fd);
        return;
    }

    s_echo_listen_fd = server_fd;
    rt_kprintf("[WIFI_AP] echo server listening on port %u\r\n",
               (unsigned int)APP_WIFI_AP_ECHO_PORT);

    while (s_echo_stop == 0U) {
        client_addr_len = sizeof(client_addr);
        client_fd = (rt_int32_t)accept(server_fd,
                                      (struct sockaddr *)&client_addr,
                                      &client_addr_len);
        if (client_fd < 0) {
            rt_thread_mdelay(100U);
            continue;
        }

        rt_kprintf("[WIFI_AP] echo client connected\r\n");
        while ((s_echo_stop == 0U) && (client_fd >= 0)) {
            recv_len = recv(client_fd, s_echo_buf, sizeof(s_echo_buf) - 1U, 0);
            if (recv_len <= 0) {
                break;
            }
            s_echo_buf[recv_len] = '\0';
            rt_kprintf("[WIFI_AP] echo recv(%d): %s\r\n", recv_len, s_echo_buf);
            send_len = send(client_fd, s_echo_buf, recv_len, 0);
            if (send_len != recv_len) {
                rt_kprintf("[WIFI_AP] echo send partial (%d/%d)\r\n", send_len, recv_len);
                break;
            }
        }
        (void)closesocket(client_fd);
        rt_kprintf("[WIFI_AP] echo client disconnected\r\n");
    }

    (void)closesocket(server_fd);
    s_echo_listen_fd = -1;
    rt_kprintf("[WIFI_AP] echo server stopped\r\n");
#else
    (void)param;
    rt_kprintf("[WIFI_AP] lwIP not enabled, echo server skipped\r\n");
#endif
}

static void app_wifi_ap_echo_start(void)
{
    s_echo_stop = 0U;
    s_echo_thread = rt_thread_create("ap_echo",
                                     app_wifi_ap_echo_thread,
                                     RT_NULL,
                                     APP_WIFI_AP_ECHO_STACK,
                                     APP_WIFI_AP_ECHO_PRIO,
                                     APP_WIFI_AP_ECHO_TICK);
    if (s_echo_thread != RT_NULL) {
        (void)rt_thread_startup(s_echo_thread);
    } else {
        rt_kprintf("[WIFI_AP] failed to create echo thread\r\n");
        s_echo_stop = 1U;
    }
}

static void app_wifi_ap_echo_stop(void)
{
    s_echo_stop = 1U;
#ifdef RT_USING_LWIP
    if (s_echo_listen_fd >= 0) {
        (void)shutdown(s_echo_listen_fd, SHUT_RDWR);
        (void)closesocket(s_echo_listen_fd);
        s_echo_listen_fd = -1;
    }
#endif
}

static void wifi_ap_usage(void)
{
    rt_kprintf("usage:\r\n");
    rt_kprintf("  wifi_ap start <ssid> [password]\r\n");
    rt_kprintf("  wifi_ap stop\r\n");
    rt_kprintf("  wifi_ap status\r\n");
    rt_kprintf("  wifi_ap echo_start / echo_stop  (调试: 2025 端口 echo, 与收流互斥)\r\n");
}

int app_wifi_ap_start(const char *ssid, const char *password)
{
    rt_err_t ret;
    rt_bool_t open_net;

    if ((ssid == RT_NULL) || (ssid[0] == '\0')) {
        rt_kprintf("[WIFI_AP] ssid is empty\r\n");
        return -1;
    }

    /* 三模式互斥：先停掉 STA 和 P2P */
    app_wifi_sta_stop();
    app_wifi_p2p_ap_deinit();

    ret = rt_wlan_set_mode(RT_WLAN_DEVICE_AP_NAME, RT_WLAN_AP);
    if (ret != RT_EOK) {
        rt_kprintf("[WIFI_AP] set mode failed: %d\r\n", (int)ret);
        return -1;
    }

    open_net = ((password == RT_NULL) || (password[0] == '\0')) ? RT_TRUE : RT_FALSE;

    /* 先置位，便于切换模式时能停掉正在启动的 AP */
    s_ap_inited = 1U;

    rt_kprintf("[WIFI_AP] starting: ssid=\"%s\" %s\r\n", ssid, open_net ? "(open)" : "(WPA2)");

    /* SDK 约定：开放网络必须传 RT_NULL，不能传空串 */
    ret = rt_wlan_start_ap(ssid, open_net ? RT_NULL : password);
    if (ret != RT_EOK) {
        rt_kprintf("[WIFI_AP] start failed: %d\r\n", (int)ret);
        s_ap_inited = 0U;
        return -1;
    }

    rt_kprintf("[WIFI_AP] started: ssid=\"%s\" (board ip 192.168.13.1)\r\n", ssid);

    /* AP 起来后自动启动 TCP echo server (端口同 SV_WIFI_SERVER_PORT_CFG=2025)
       @note 与 app_wifi_nv 收流共用端口, 二者不可同时启用; msh 命令仍可单独控制 */
    app_wifi_ap_echo_start();

    return 0;
}

void app_wifi_ap_stop(void)
{
    if (s_ap_inited == 0U) {
        return;
    }

    app_wifi_ap_echo_stop();
    (void)rt_wlan_ap_stop();
    s_ap_inited = 0U;
    rt_kprintf("[WIFI_AP] stopped\r\n");
}

static int app_wifi_ap_cmd(int argc, char **argv)
{
    if (argc < 2) {
        wifi_ap_usage();
        return 0;
    }

    if (strcmp(argv[1], "status") == 0) {
        rt_kprintf("[WIFI_AP] inited=%d\r\n", (int)s_ap_inited);
        return 0;
    }

    if (strcmp(argv[1], "stop") == 0) {
        app_wifi_ap_stop();
        return 0;
    }

    if (strcmp(argv[1], "echo_start") == 0) {
        app_wifi_ap_echo_start();
        return 0;
    }

    if (strcmp(argv[1], "echo_stop") == 0) {
        app_wifi_ap_echo_stop();
        return 0;
    }

    if (strcmp(argv[1], "start") == 0) {
        if (argc < 3) {
            wifi_ap_usage();
            return -1;
        }
        return (app_wifi_ap_start(argv[2], (argc >= 4) ? argv[3] : RT_NULL) == 0) ? 0 : -1;
    }

    wifi_ap_usage();
    return -1;
}
MSH_CMD_EXPORT_ALIAS(app_wifi_ap_cmd, wifi_ap, WiFi SoftAP: start/stop/status);
