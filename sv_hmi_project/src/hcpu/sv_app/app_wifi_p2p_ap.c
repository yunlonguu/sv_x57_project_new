/**
 ******************************************************************************
 * @file   app_wifi_p2p_ap.c
 * @brief  WiFi P2P GO 验证模块实现 (SDK 原厂接口)
 *
 * 参考: sv_sdk-2.5/example/rt_device/wifi/p2p/src/main.c
 *
 * 实现流程与 example 一致:
 *   1) rt_wlan_set_mode(AP_DEVICE, RT_WLAN_AP)
 *   2) 线程中 rt_wlan_p2p_go_start(ssid, password)
 *   3) P2P GO 启动后创建 TCP echo server, 端口 8888
 *   4) msh 命令 p2p_ap_stop 调 rt_wlan_p2p_go_stop()
 *
 * @note example 使用 "wlan0" 作为 AP 设备; 本工程 AIC8800D40L 注册
 *       wlan0=STA_ONLY、wlan1=AP_ONLY, 因此使用 RT_WLAN_DEVICE_AP_NAME("wlan1")。
 * @note rt_wlan_p2p_go_start() 强制 password 长度 >= 8。
 *       用户要求密码 "123456" 仅 6 位, 本模块检测到后自动使用 "12345678" 并打印日志。
 ******************************************************************************
 */
#include <rtthread.h>
#include <string.h>
#include <wlan_mgnt.h>
#include <errno.h>

#include "app_wifi_p2p_ap.h"
#include "app_wifi_sta.h"
#include "app_wifi_ap.h"

#ifdef RT_USING_LWIP
#include <lwip/sockets.h>
#endif

/* ======================================================================
 * 配置
 * ====================================================================== */
#define APP_WIFI_P2P_AP_DEV_NAME       RT_WLAN_DEVICE_AP_NAME
#define APP_WIFI_P2P_AP_SSID           "SVCAST_0001"
#define APP_WIFI_P2P_AP_PASSWORD       "123456"
#define APP_WIFI_P2P_AP_PASSWORD_FIX   "12345678"

#define APP_WIFI_P2P_AP_ECHO_PORT      8888U
#define APP_WIFI_P2P_AP_ECHO_BUF_SIZE  256U

#define APP_WIFI_P2P_AP_THREAD_STACK  4096U
#define APP_WIFI_P2P_AP_THREAD_PRIO   20U
#define APP_WIFI_P2P_AP_THREAD_TICK   10U

#define APP_WIFI_P2P_AP_ECHO_STACK    4096U
#define APP_WIFI_P2P_AP_ECHO_PRIO     20U
#define APP_WIFI_P2P_AP_ECHO_TICK     10U

/* ======================================================================
 * 私有数据
 * ====================================================================== */
static rt_thread_t s_p2p_ap_thread   = RT_NULL;
static rt_thread_t s_echo_thread     = RT_NULL;
static rt_int32_t  s_echo_listen_fd  = -1;
static rt_uint8_t  s_p2p_ap_inited   = 0U;
static rt_uint8_t  s_echo_stop       = 0U;

/* echo server 仅由单个 echo 线程访问, 放静态区避免 256B 栈缓冲 */
static char s_echo_buf[APP_WIFI_P2P_AP_ECHO_BUF_SIZE];

/* ======================================================================
 * 私有函数
 * ====================================================================== */
static const char *app_wifi_p2p_ap_get_password(void)
{
    size_t len = strlen(APP_WIFI_P2P_AP_PASSWORD);

    if (len < 8U) {
        rt_kprintf("[P2P_AP] configured password '%s' len=%d < 8, use '%s'\r\n",
                   APP_WIFI_P2P_AP_PASSWORD, (int)len, APP_WIFI_P2P_AP_PASSWORD_FIX);
        return APP_WIFI_P2P_AP_PASSWORD_FIX;
    }
    return APP_WIFI_P2P_AP_PASSWORD;
}

static void app_wifi_p2p_ap_echo_thread(void *param)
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
        rt_kprintf("[P2P_AP] echo socket create failed\r\n");
        return;
    }

    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        rt_kprintf("[P2P_AP] echo setsockopt failed (errno=%d)\r\n", (int)errno);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family      = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port        = htons(APP_WIFI_P2P_AP_ECHO_PORT);

    if ((bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) ||
        (listen(server_fd, 1) < 0)) {
        rt_kprintf("[P2P_AP] echo bind/listen failed (errno=%d)\r\n", (int)errno);
        (void)closesocket(server_fd);
        return;
    }

    s_echo_listen_fd = server_fd;
    rt_kprintf("[P2P_AP] echo server listening on port %u\r\n",
               (unsigned int)APP_WIFI_P2P_AP_ECHO_PORT);

    while (s_echo_stop == 0U) {
        client_addr_len = sizeof(client_addr);
        client_fd = (rt_int32_t)accept(server_fd,
                                      (struct sockaddr *)&client_addr,
                                      &client_addr_len);
        if (client_fd < 0) {
            rt_thread_mdelay(100U);
            continue;
        }

        rt_kprintf("[P2P_AP] echo client connected\r\n");
        while ((s_echo_stop == 0U) && (client_fd >= 0)) {
            recv_len = recv(client_fd, s_echo_buf, sizeof(s_echo_buf) - 1U, 0);
            if (recv_len <= 0) {
                break;
            }
            s_echo_buf[recv_len] = '\0';
            rt_kprintf("[P2P_AP] echo recv(%d): %s\r\n", recv_len, s_echo_buf);
            send_len = send(client_fd, s_echo_buf, recv_len, 0);
            if (send_len != recv_len) {
                rt_kprintf("[P2P_AP] echo send partial (%d/%d)\r\n", send_len, recv_len);
                break;
            }
        }
        (void)closesocket(client_fd);
        rt_kprintf("[P2P_AP] echo client disconnected\r\n");
    }

    (void)closesocket(server_fd);
    s_echo_listen_fd = -1;
    rt_kprintf("[P2P_AP] echo server stopped\r\n");
#else
    (void)param;
    rt_kprintf("[P2P_AP] lwIP not enabled, echo server skipped\r\n");
#endif
}

static void app_wifi_p2p_ap_start_thread(void *param)
{
    rt_err_t ret;
    const char *password = app_wifi_p2p_ap_get_password();
    int password_len;

    (void)param;

    password_len = (int)strlen(password);

    rt_kprintf("[P2P_AP] Starting P2P GO: SSID=\"%s\"\r\n", APP_WIFI_P2P_AP_SSID);

    ret = rt_wlan_p2p_go_start(APP_WIFI_P2P_AP_SSID, password);
    if (ret != RT_EOK) {
        rt_kprintf("[P2P_AP] P2P GO start failed! error: %d\r\n", (int)ret);
        return;
    }

    rt_kprintf("[P2P_AP] P2P GO started (pwd_len=%d)\r\n", password_len);

    s_echo_thread = rt_thread_create("p2p_echo",
                                     app_wifi_p2p_ap_echo_thread,
                                     RT_NULL,
                                     APP_WIFI_P2P_AP_ECHO_STACK,
                                     APP_WIFI_P2P_AP_ECHO_PRIO,
                                     APP_WIFI_P2P_AP_ECHO_TICK);
    if (s_echo_thread != RT_NULL) {
        ret = rt_thread_startup(s_echo_thread);
        if (ret != RT_EOK) {
            rt_kprintf("[P2P_AP] Failed to startup echo thread! error: %d\r\n", (int)ret);
        }
    } else {
        rt_kprintf("[P2P_AP] Failed to create echo server thread!\r\n");
    }
}

static int app_wifi_p2p_ap_stop_cmd(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    app_wifi_p2p_ap_deinit();
    return 0;
}
MSH_CMD_EXPORT_ALIAS(app_wifi_p2p_ap_stop_cmd, p2p_ap_stop, stop P2P GO mode and TCP echo server);

static int app_wifi_p2p_ap_start_cmd(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    app_wifi_p2p_ap_init();
    return 0;
}
MSH_CMD_EXPORT_ALIAS(app_wifi_p2p_ap_start_cmd, p2p_ap_start, start P2P GO mode and TCP echo server);

/* ======================================================================
 * 公共函数
 * ====================================================================== */
void app_wifi_p2p_ap_deinit(void)
{
    rt_err_t ret;

    /* 未启动过且当前也没有 P2P：静默返回（三模式互斥时会被频繁调用） */
    if ((s_p2p_ap_inited == 0U) && (rt_wlan_p2p_go_is_active() == RT_FALSE)) {
        return;
    }

    if (rt_wlan_p2p_go_is_active() == RT_FALSE) {
        s_p2p_ap_inited = 0U;
        return;
    }

#ifdef RT_USING_LWIP
    s_echo_stop = 1U;
    if (s_echo_listen_fd >= 0) {
        (void)shutdown(s_echo_listen_fd, SHUT_RDWR);
        (void)closesocket(s_echo_listen_fd);
        s_echo_listen_fd = -1;
    }
#endif

    ret = rt_wlan_p2p_go_stop();
    if (ret != RT_EOK) {
        rt_kprintf("[P2P_AP] P2P GO stop failed! error: %d\r\n", (int)ret);
    } else {
        rt_kprintf("[P2P_AP] P2P GO stopped\r\n");
    }

    s_p2p_ap_inited = 0U;
}
void app_wifi_p2p_ap_init(void)
{
    rt_err_t ret;

    if (s_p2p_ap_inited != 0U) {
        return;
    }
    s_echo_stop = 0U;

    /* 三模式互斥: 启动 P2P 前先停掉正在工作的 STA/AP */
    app_wifi_sta_stop();
    app_wifi_ap_stop();

    /* 与 example 一致: 先设置 AP 模式, 再由独立线程启动 P2P GO */
    ret = rt_wlan_set_mode(APP_WIFI_P2P_AP_DEV_NAME, RT_WLAN_AP);
    if (ret != RT_EOK) {
        rt_kprintf("[P2P_AP] set AP mode failed! dev=%s error=%d\r\n",
                   APP_WIFI_P2P_AP_DEV_NAME, (int)ret);
        return;
    }
    s_p2p_ap_inited = 1U;

    s_p2p_ap_thread = rt_thread_create("p2p_ap",
                                       app_wifi_p2p_ap_start_thread,
                                       RT_NULL,
                                       APP_WIFI_P2P_AP_THREAD_STACK,
                                       APP_WIFI_P2P_AP_THREAD_PRIO,
                                       APP_WIFI_P2P_AP_THREAD_TICK);
    if (s_p2p_ap_thread != RT_NULL) {
        ret = rt_thread_startup(s_p2p_ap_thread);
        if (ret != RT_EOK) {
            rt_kprintf("[P2P_AP] Failed to startup p2p_go thread! error: %d\r\n", (int)ret);
            s_p2p_ap_inited = 0U;
        }
    } else {
        rt_kprintf("[P2P_AP] Failed to create P2P GO thread!\r\n");
        s_p2p_ap_inited = 0U;
    }
}
