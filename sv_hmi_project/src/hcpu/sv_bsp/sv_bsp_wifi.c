/**
 * @file sv_bsp_wifi.c
 * @brief BSP 层 WiFi 模块实现 (板级适配 + 链路管理 + 事件中转)
 * @date 2026-10-10
 * @note 分层: Server(socket/业务) -> BSP(本层) -> HAL(hal_sdio 控制器)
 *            -> 第三方库(libswt6621sl: SDIO 传输 + WiFi 驱动 + 802.11 协议)
 *       本层职责:
 *         1) 板级适配 —— 引脚(复用/GPIO) + 电源上电时序 + SDIO 控制器初始化
 *         2) 链路管理 —— 按角色设置 WLAN 模式 + 连接/断开 AP
 *         3) 事件中转 —— 把 SDK WLAN 事件翻译为 sv_wifi_event_t 并透传给 Server
 *       SDIO 数据收发/私有传输帧/固件加载均在第三方库内部完成, 本层不参与;
 *       网络数据由库注册的 netif 直接进 lwIP, Server 层用 socket 取用
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_bsp_wifi.h"
#include "sv_bsp_wifi_cfg.h"
#include "sv_bsp_common_cfg.h"   /* 引入 SV_WIFI_DEV_NAME_CFG / SV_WIFI_SDIO_CHANNEL_CFG */
#include "common_typedefs.h"
#include "common_log.h"
#include <string.h>

/*
 * WiFi 协议栈总开关: 未使能 RT_USING_WIFI 时, 本文件退化为编译期存根,
 * 工程照常构建; 启用 WiFi 只需在工程配置打开相关开关, 本文件无需改动。
 */
#ifdef RT_USING_WIFI
#include "hal_sdio.h"
#include "hal_gpio.h"
#include <rtthread.h>
#include <wlan_mgnt.h>           /* rt_wlan_* (SDK WLAN 框架: 模式/连接/事件) */

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** @brief SDK 注册的 WLAN 设备名 (板级宏, 与 SKW_DEV_NAME 保持一致) */
#define SV_BSP_WIFI_DEV_NAME            SV_WIFI_DEV_NAME_CFG

/** @brief WiFi 模组挂载的 SDIO 控制器物理通道 */
#define SV_BSP_WIFI_SDIO_CHANNEL        SV_WIFI_SDIO_CHANNEL_CFG

/** @brief 电源上电后等待模组内部固件启动的时间 (ms) */
#define SV_BSP_WIFI_POWER_ON_DELAY_MS   (200U)

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief BSP 层 WiFi 运行状态
 */
typedef struct {
    sv_bool_t                  is_inited;   /* 模块已初始化                */
    sv_bool_t                  dev_opened;  /* WLAN 设备已打开             */
    sv_wifi_state_t            state;       /* 当前状态机状态              */
    sv_bsp_wifi_default_cfg_t  cfg;         /* 生效中的板级配置 (init 时拷贝) */
    sv_wifi_event_callback_t   callback;    /* 上层(Server)事件回调        */
} s_bsp_wifi_var_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief BSP 层 WiFi 运行状态 */
static s_bsp_wifi_var_t s_bsp_wifi_var;

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

static sv_err_t bsp_wifi_gpio_init(void);
static void     bsp_wifi_gpio_deinit(void);
static sv_err_t bsp_wifi_power_set(sv_bool_t is_on);
static sv_err_t bsp_wifi_wlan_dev_open(void);
static void     bsp_wifi_notify(sv_wifi_event_type_t type, const sv_wifi_event_info_t *info);
static void     bsp_wifi_wlan_event_handler(int event, struct rt_wlan_buff *buff, void *parameter);

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */

/**
 * @brief 按板级引脚表配置全部 WiFi 引脚
 * @note  SDIO2 信号脚为复用模式, 电源/唤醒脚为普通 GPIO; 引脚号 0 视为未使用
 */
static sv_err_t bsp_wifi_gpio_init(void)
{
    const sv_bsp_wifi_pin_map_t *map = sv_bsp_wifi_cfg_get_pin_map();
    sv_hal_gpio_config_t         gpio_cfg;
    sv_uint32_t                  i;

    if ((map == SV_NULL) || (map->pins == SV_NULL) || (map->pin_count == 0U)) {
        SV_LOG_INFO("[BSP_WIFI] pin map invalid\r\n");
        return SV_ERROR;
    }

    for (i = 0U; i < (sv_uint32_t)map->pin_count; i++) {
        const sv_bsp_wifi_pin_item_t *item = &map->pins[i];

        if (item->gpio_pin == 0U) {
            continue;                           /* 0 = 该引脚未使用 */
        }

        (void)memset(&gpio_cfg, 0, sizeof(gpio_cfg));
        gpio_cfg.gpio_pin            = item->gpio_pin;
        gpio_cfg.gpio_mode           = item->gpio_mode;
        gpio_cfg.gpio_pull           = item->pull;
        gpio_cfg.gpio_level          = SV_GPIO_LEVEL_LOW;
        gpio_cfg.gpio_out_type       = SV_GPIO_OUT_TYPE_PP;
        gpio_cfg.gpio_alternate_func = item->alt_func;

        if (hal_gpio_init(&gpio_cfg) != SV_IO_IN_OK) {
            SV_LOG_INFO("[BSP_WIFI] gpio init fail (pin=%u)\r\n",
                        (unsigned int)item->gpio_pin);
            return SV_ERROR;
        }
    }

    return SV_OK;
}

/**
 * @brief 释放本层配置过的全部 WiFi 引脚
 */
static void bsp_wifi_gpio_deinit(void)
{
    const sv_bsp_wifi_pin_map_t *map = sv_bsp_wifi_cfg_get_pin_map();
    sv_uint32_t                  i;

    if ((map == SV_NULL) || (map->pins == SV_NULL)) {
        return;
    }

    for (i = 0U; i < (sv_uint32_t)map->pin_count; i++) {
        if (map->pins[i].gpio_pin == 0U) {
            continue;
        }
        (void)hal_gpio_deinit_pin(map->pins[i].gpio_pin);
    }
}

/**
 * @brief 控制模组电源使能脚 (高有效)
 */
static sv_err_t bsp_wifi_power_set(sv_bool_t is_on)
{
    sv_uint32_t pin = (sv_uint32_t)SV_WIFI_POWER_PIN_CFG;

    if (pin == 0U) {
        return SV_OK;                           /* 板级未接电源控制脚 */
    }

    if (hal_gpio_set_level(&pin, (is_on != SV_FALSE) ?
                           SV_GPIO_LEVEL_HIGH : SV_GPIO_LEVEL_LOW) != SV_IO_IN_OK) {
        SV_LOG_INFO("[BSP_WIFI] power %s fail\r\n", (is_on != SV_FALSE) ? "on" : "off");
        return SV_ERROR;
    }

    return SV_OK;
}

/**
 * @brief 查找并打开第三方库注册的 WLAN 设备
 */
static sv_err_t bsp_wifi_wlan_dev_open(void)
{
    rt_device_t dev = rt_device_find(SV_BSP_WIFI_DEV_NAME);

    if (dev == RT_NULL) {
        SV_LOG_INFO("[BSP_WIFI] wlan device '%s' not found\r\n", SV_BSP_WIFI_DEV_NAME);
        return SV_ERROR;
    }

    if (rt_device_open(dev, RT_DEVICE_FLAG_RDWR) != RT_EOK) {
        SV_LOG_INFO("[BSP_WIFI] wlan device '%s' open fail\r\n", SV_BSP_WIFI_DEV_NAME);
        return SV_ERROR;
    }

    return SV_OK;
}

/**
 * @brief 事件上抛给上层 (Server)
 */
static void bsp_wifi_notify(sv_wifi_event_type_t type, const sv_wifi_event_info_t *info)
{
    sv_wifi_event_t event;

    (void)memset(&event, 0, sizeof(event));
    event.event = type;
    if (info != SV_NULL) {
        event.info = *info;
    }

    if (s_bsp_wifi_var.callback != SV_NULL) {
        s_bsp_wifi_var.callback(&event);
    }
}

/**
 * @brief SDK WLAN 事件回调: 翻译为 sv_wifi_event_t 并同步本地状态机
 * @note  本回调在 SDK/驱动上下文中执行, 只做状态更新与转发, 不做耗时操作
 */
static void bsp_wifi_wlan_event_handler(int event, struct rt_wlan_buff *buff, void *parameter)
{
    sv_wifi_event_info_t info;
    sv_wifi_event_type_t type;

    (void)parameter;
    (void)memset(&info, 0, sizeof(info));

    switch (event) {
    case RT_WLAN_EVT_AP_START:                  /* SoftAP 启动成功: 网络就绪 (等价于 STA 的 READY) */
        type = SV_WIFI_EVENT_GOT_IP;
        s_bsp_wifi_var.state = SV_WIFI_STATE_NETIF_READY;
        /* AP 网关 IP 为固定板级值, buff->data 是 rt_wlan_info 而非 IP, 不从中取 IP */
        (void)memcpy(info.ip.ip, SV_WIFI_SERVER_IP_CFG,
                     (sizeof(info.ip.ip) - 1U) < sizeof(SV_WIFI_SERVER_IP_CFG) ?
                     (sizeof(info.ip.ip) - 1U) : sizeof(SV_WIFI_SERVER_IP_CFG));
        info.ip.is_valid = 1U;
        break;

    case RT_WLAN_EVT_AP_ASSOCIATED:             /* 投屏端(STA)关联进热点 */
        type = SV_WIFI_EVENT_CONNECTED;
        s_bsp_wifi_var.state  = SV_WIFI_STATE_CONNECTED;
        info.conn.status      = 1U;
        info.conn.is_valid    = 1U;
        break;

    case RT_WLAN_EVT_AP_DISASSOCIATED:          /* 投屏端离开热点 */
    case RT_WLAN_EVT_AP_STOP:                   /* SoftAP 停止 */
        type = SV_WIFI_EVENT_DISCONNECTED;
        s_bsp_wifi_var.state  = SV_WIFI_STATE_IDLE;
        info.conn.status      = 0U;
        info.conn.is_valid    = 1U;
        break;

    default:
        return;                                 /* 未关心的事件不上抛 */
    }

    bsp_wifi_notify(type, &info);
}

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

const sv_bsp_wifi_default_cfg_t *sv_bsp_wifi_get_default_cfg(void)
{
    return sv_bsp_wifi_cfg_get_default_cfg();
}

sv_wifi_err_t sv_bsp_wifi_init(const sv_bsp_wifi_default_cfg_t *cfg)
{
    sv_hal_sdio_config_t sdio_cfg;

    if (cfg == SV_NULL) {
        return SV_WIFI_ERROR_PARAM;
    }
    if (s_bsp_wifi_var.is_inited != SV_FALSE) {
        return SV_WIFI_OK;                      /* 幂等 */
    }

    s_bsp_wifi_var.callback = SV_NULL;
    s_bsp_wifi_var.state    = SV_WIFI_STATE_IDLE;
    s_bsp_wifi_var.cfg      = *cfg;

    /* 1) 板级引脚: SDIO 信号脚(复用) + 电源/唤醒控制脚(GPIO) */
    if (bsp_wifi_gpio_init() != SV_OK) {
        return SV_WIFI_ERROR;
    }

    /* 2) 模组上电并等待其内部固件启动 */
    if (bsp_wifi_power_set(SV_TRUE) != SV_OK) {
        bsp_wifi_gpio_deinit();
        return SV_WIFI_ERROR;
    }
    rt_thread_mdelay(SV_BSP_WIFI_POWER_ON_DELAY_MS);

    /* 3) SDIO 控制器初始化 (含电源等待与枚举就绪轮询) */
    sdio_cfg.physical_channel = SV_BSP_WIFI_SDIO_CHANNEL;
    if (hal_sdio_init(&sdio_cfg) != SV_OK) {
        (void)bsp_wifi_power_set(SV_FALSE);
        bsp_wifi_gpio_deinit();
        return SV_WIFI_ERROR;
    }

    /* 4) 打开第三方库注册的 WLAN 设备 (SDIO 传输/驱动/固件均在库内) */
    if (bsp_wifi_wlan_dev_open() != SV_OK) {
        (void)hal_sdio_deinit();
        (void)bsp_wifi_power_set(SV_FALSE);
        bsp_wifi_gpio_deinit();
        return SV_WIFI_ERROR;
    }
    s_bsp_wifi_var.dev_opened = SV_TRUE;

    /* 5) 注册 WLAN 事件 (SoftAP 事件翻译后透传给 Server) */
    (void)rt_wlan_register_event_handler(RT_WLAN_EVT_AP_START,
                                         bsp_wifi_wlan_event_handler, SV_NULL);
    (void)rt_wlan_register_event_handler(RT_WLAN_EVT_AP_STOP,
                                         bsp_wifi_wlan_event_handler, SV_NULL);
    (void)rt_wlan_register_event_handler(RT_WLAN_EVT_AP_ASSOCIATED,
                                         bsp_wifi_wlan_event_handler, SV_NULL);
    (void)rt_wlan_register_event_handler(RT_WLAN_EVT_AP_DISASSOCIATED,
                                         bsp_wifi_wlan_event_handler, SV_NULL);

    s_bsp_wifi_var.is_inited = SV_TRUE;
    SV_LOG_INFO("[BSP_WIFI] init ok (dev=%s, role=%d)\r\n",
                SV_BSP_WIFI_DEV_NAME, (int)cfg->role);

    return SV_WIFI_OK;
}

sv_wifi_err_t sv_bsp_wifi_deinit(void)
{
    rt_device_t dev;

    if (s_bsp_wifi_var.is_inited == SV_FALSE) {
        return SV_WIFI_OK;                      /* 幂等 */
    }

    /* 逆序清理: 注销事件 -> 停 AP -> 关闭设备 -> 控制器 -> 断电 -> 释放引脚 */
    (void)rt_wlan_unregister_event_handler(RT_WLAN_EVT_AP_START);
    (void)rt_wlan_unregister_event_handler(RT_WLAN_EVT_AP_STOP);
    (void)rt_wlan_unregister_event_handler(RT_WLAN_EVT_AP_ASSOCIATED);
    (void)rt_wlan_unregister_event_handler(RT_WLAN_EVT_AP_DISASSOCIATED);
    if (s_bsp_wifi_var.cfg.role == SV_WIFI_ROLE_SOFTAP) {
        (void)rt_wlan_ap_stop();
    } else {
        (void)rt_wlan_disconnect();
    }

    if (s_bsp_wifi_var.dev_opened != SV_FALSE) {
        dev = rt_device_find(SV_BSP_WIFI_DEV_NAME);
        if (dev != RT_NULL) {
            (void)rt_device_close(dev);
        }
        s_bsp_wifi_var.dev_opened = SV_FALSE;
    }

    (void)hal_sdio_deinit();
    (void)bsp_wifi_power_set(SV_FALSE);
    bsp_wifi_gpio_deinit();

    (void)memset(&s_bsp_wifi_var, 0, sizeof(s_bsp_wifi_var));

    SV_LOG_INFO("[BSP_WIFI] deinit ok\r\n");

    return SV_WIFI_OK;
}

sv_wifi_err_t sv_bsp_wifi_start(void)
{
    if (s_bsp_wifi_var.is_inited == SV_FALSE) {
        return SV_WIFI_ERROR_NOT_INIT;
    }

    if (s_bsp_wifi_var.cfg.role == SV_WIFI_ROLE_SOFTAP) {
        /* SoftAP: 设置 AP_ONLY 设备(wlan1)为 AP 模式并启动热点;
           rt_wlan_start_ap() 内部阻塞等待 AP_START 事件 (超时 10s) */
        if (rt_wlan_set_mode(SV_BSP_WIFI_DEV_NAME, RT_WLAN_AP) != RT_EOK) {
            SV_LOG_INFO("[BSP_WIFI] set AP mode fail (%s)\r\n", SV_BSP_WIFI_DEV_NAME);
            return SV_WIFI_ERROR;
        }
        if (rt_wlan_start_ap((const char *)s_bsp_wifi_var.cfg.ssid,
                             (const char *)s_bsp_wifi_var.cfg.password) != RT_EOK) {
            SV_LOG_INFO("[BSP_WIFI] start AP fail (ssid=%s)\r\n",
                        (const char *)s_bsp_wifi_var.cfg.ssid);
            return SV_WIFI_ERROR_CONNECT_FAILED;
        }
        SV_LOG_INFO("[BSP_WIFI] AP started (ssid=%s, gw=%s)\r\n",
                    (const char *)s_bsp_wifi_var.cfg.ssid,
                    (const char *)s_bsp_wifi_var.cfg.server_ip);
    } else if (s_bsp_wifi_var.cfg.role == SV_WIFI_ROLE_STA) {
        if (rt_wlan_set_mode(SV_BSP_WIFI_DEV_NAME, RT_WLAN_STATION) != RT_EOK) {
            SV_LOG_INFO("[BSP_WIFI] set station mode fail\r\n");
            return SV_WIFI_ERROR;
        }
    } else {
        return SV_WIFI_ERROR_PARAM;
    }

    s_bsp_wifi_var.state = SV_WIFI_STATE_IDLE;

    return SV_WIFI_OK;
}

sv_wifi_err_t sv_bsp_wifi_stop(void)
{
    if (s_bsp_wifi_var.is_inited == SV_FALSE) {
        return SV_WIFI_ERROR_NOT_INIT;
    }

    if (s_bsp_wifi_var.cfg.role == SV_WIFI_ROLE_SOFTAP) {
        (void)rt_wlan_ap_stop();
    } else {
        (void)sv_bsp_wifi_disconnect();
    }
    (void)rt_wlan_set_mode(SV_BSP_WIFI_DEV_NAME, RT_WLAN_NONE);
    s_bsp_wifi_var.state = SV_WIFI_STATE_IDLE;

    return SV_WIFI_OK;
}

sv_wifi_err_t sv_bsp_wifi_connect(void)
{
    rt_err_t ret;

    if (s_bsp_wifi_var.is_inited == SV_FALSE) {
        return SV_WIFI_ERROR_NOT_INIT;
    }

    /* SoftAP 模式下热点由 start() 启动, 投屏端是被动连入, 本端无需主动 connect */
    if (s_bsp_wifi_var.cfg.role == SV_WIFI_ROLE_SOFTAP) {
        return SV_WIFI_OK;
    }

    s_bsp_wifi_var.state = SV_WIFI_STATE_CONNECTING;

    /* STA: 仅发起连接, 连上/失败由事件异步通知 */
    ret = rt_wlan_connect((const char *)s_bsp_wifi_var.cfg.ssid,
                          (const char *)s_bsp_wifi_var.cfg.password);
    if (ret != RT_EOK) {
        s_bsp_wifi_var.state = SV_WIFI_STATE_IDLE;
        SV_LOG_INFO("[BSP_WIFI] connect fail (ret=%d)\r\n", (int)ret);
        return SV_WIFI_ERROR_CONNECT_FAILED;
    }

    return SV_WIFI_OK;
}

sv_wifi_err_t sv_bsp_wifi_disconnect(void)
{
    if (s_bsp_wifi_var.is_inited == SV_FALSE) {
        return SV_WIFI_ERROR_NOT_INIT;
    }

    if (rt_wlan_disconnect() != RT_EOK) {
        SV_LOG_INFO("[BSP_WIFI] disconnect fail\r\n");
        return SV_WIFI_ERROR;
    }

    s_bsp_wifi_var.state = SV_WIFI_STATE_IDLE;

    return SV_WIFI_OK;
}

sv_wifi_state_t sv_bsp_wifi_get_state(void)
{
    return s_bsp_wifi_var.state;
}

void sv_bsp_wifi_event_callback(sv_wifi_event_callback_t callback)
{
    s_bsp_wifi_var.callback = callback;
}

#else /* !RT_USING_WIFI */

/* ======================================================================
 * 未使能 WiFi 协议栈时的存根实现
 * ======================================================================
 * 供未适配 WiFi 的构建使用: 接口签名保持不变, 调用方无需条件编译。
 * 需要启用时打开 RT_USING_WIFI / RT_USING_LWIP / BSP_WIFI_SWT6621 等开关即可。
 */

const sv_bsp_wifi_default_cfg_t *sv_bsp_wifi_get_default_cfg(void)
{
    return sv_bsp_wifi_cfg_get_default_cfg();   /* 板级常量, 与协议栈无关 */
}

sv_wifi_err_t sv_bsp_wifi_init(const sv_bsp_wifi_default_cfg_t *cfg)
{
    (void)cfg;
    SV_LOG_INFO("[BSP_WIFI] RT_USING_WIFI not enabled, init skipped\r\n");
    return SV_WIFI_ERROR;
}

sv_wifi_err_t sv_bsp_wifi_deinit(void)
{
    return SV_WIFI_OK;
}

sv_wifi_err_t sv_bsp_wifi_start(void)
{
    return SV_WIFI_ERROR_NOT_INIT;
}

sv_wifi_err_t sv_bsp_wifi_stop(void)
{
    return SV_WIFI_ERROR_NOT_INIT;
}

sv_wifi_err_t sv_bsp_wifi_connect(void)
{
    return SV_WIFI_ERROR_NOT_INIT;
}

sv_wifi_err_t sv_bsp_wifi_disconnect(void)
{
    return SV_WIFI_ERROR_NOT_INIT;
}

sv_wifi_state_t sv_bsp_wifi_get_state(void)
{
    return SV_WIFI_STATE_IDLE;
}

void sv_bsp_wifi_event_callback(sv_wifi_event_callback_t callback)
{
    (void)callback;
}

#endif /* RT_USING_WIFI */
