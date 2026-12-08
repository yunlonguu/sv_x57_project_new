/**
 * @file sv_bsp_wifi_cfg.c
 * @brief BSP 层 WiFi 板级配置实现 (引脚映射表)
 * @date 2026-09-23
 * @note WiFi 模组 SWT6621S 走 SDIO2, 引脚宏见 sv_bsp_common_cfg.h 第 17 节
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_bsp_wifi_cfg.h"
#include "sv_bsp_common_cfg.h"   /* 引入 SV_WIFI_*_CFG 板级配置宏 */
#include "common_typedefs.h"

/* ======================================================================
 * 板级常量表 (Board Configuration Tables)
 * ====================================================================== */

/**
 * @brief WiFi 模组(SWT6621S)引脚映射表
 * @note 引脚依据: 本板管脚表 SVLB586-7.0TFT Cluster_V1 + SDK 同芯片族参考板配置
 *       (SDIO2 六根信号与参考板一致; 控制脚按本板: WIFI/BT_EN=PB58,
 *        MCU_WAKE_BT=PB59, WIFI_WAKE_HOST=PB57)
 *       与本板 bsp_pinmux.c:BSP_sd2_pinmux_config();
 *       本工程 hal_gpio_cfg.c 中 SV_GPIO_AF_SDC0_*(SDIO2) 仅
 *       PA70/PA75/PA76/PA77/PA79/PA81 支持, 与下表信号脚一一对应
 * @note 前 6 项 = SDIO2 信号脚(复用模式); 后 3 项 = 模组控制脚(普通 GPIO)
 */
static const sv_bsp_wifi_pin_item_t s_wifi_pins[] = {
    /* SDIO2 信号脚 (4-bit 总线, 复用模式) */
    { .gpio_pin = SV_WIFI_SDIO_CLK_PIN_CFG, .gpio_mode = SV_GPIO_MODE_ALTERNATE, .alt_func = SV_WIFI_SDIO_CLK_FUNC_CFG, .pull = SV_WIFI_SDIO_CLK_PULL_CFG },  /* SD2_CLK  : PA77 */
    { .gpio_pin = SV_WIFI_SDIO_CMD_PIN_CFG, .gpio_mode = SV_GPIO_MODE_ALTERNATE, .alt_func = SV_WIFI_SDIO_CMD_FUNC_CFG, .pull = SV_WIFI_SDIO_CMD_PULL_CFG },  /* SD2_CMD  : PA70 */
    { .gpio_pin = SV_WIFI_SDIO_D0_PIN_CFG, .gpio_mode = SV_GPIO_MODE_ALTERNATE, .alt_func = SV_WIFI_SDIO_D0_FUNC_CFG, .pull = SV_WIFI_SDIO_D0_PULL_CFG },  /* SD2_DIO0 : PA76 */
    { .gpio_pin = SV_WIFI_SDIO_D1_PIN_CFG, .gpio_mode = SV_GPIO_MODE_ALTERNATE, .alt_func = SV_WIFI_SDIO_D1_FUNC_CFG, .pull = SV_WIFI_SDIO_D1_PULL_CFG },  /* SD2_DIO1 : PA75 */
    { .gpio_pin = SV_WIFI_SDIO_D2_PIN_CFG, .gpio_mode = SV_GPIO_MODE_ALTERNATE, .alt_func = SV_WIFI_SDIO_D2_FUNC_CFG, .pull = SV_WIFI_SDIO_D2_PULL_CFG },  /* SD2_DIO2 : PA79 */
    { .gpio_pin = SV_WIFI_SDIO_D3_PIN_CFG, .gpio_mode = SV_GPIO_MODE_ALTERNATE, .alt_func = SV_WIFI_SDIO_D3_FUNC_CFG, .pull = SV_WIFI_SDIO_D3_PULL_CFG },  /* SD2_DIO3 : PA81 */
    /* 模组控制脚 (普通 GPIO) */
    { .gpio_pin = SV_WIFI_POWER_PIN_CFG, .gpio_mode = SV_GPIO_MODE_OUTPUT, .alt_func = SV_GPIO_AF_GPIO, .pull = SV_GPIO_PULL_NONE },  /* WIFI/BT_EN   : PB58 */
    { .gpio_pin = SV_WIFI_WAKEUP_OUT_PIN_CFG, .gpio_mode = SV_GPIO_MODE_OUTPUT, .alt_func = SV_GPIO_AF_GPIO, .pull = SV_GPIO_PULL_NONE },  /* MCU_WAKE_BT  : PB59 */
    { .gpio_pin = SV_WIFI_WAKEUP_IN_PIN_CFG, .gpio_mode = SV_GPIO_MODE_INPUT, .alt_func = SV_GPIO_AF_GPIO, .pull = SV_GPIO_PULL_UP },  /* WIFI_WAKE_HOST: PB57 */
};

/**
 * @brief WiFi 引脚映射包装表
 * @note  pin_count 通过 sizeof 自动计算, 增删引脚时无需手工修改
 */
static const sv_bsp_wifi_pin_map_t s_wifi_pin_map = {
    .pin_count = (sv_uint8_t)(sizeof(s_wifi_pins) / sizeof(s_wifi_pins[0])),
    .pins      = s_wifi_pins,
};

/**
 * @brief WiFi 板级默认配置 (角色/SSID/密码/信道/投屏服务器/帧上限)
 * @note  取值全部来自 sv_bsp_common_cfg.h 第 17 节, 修改板级参数只需改宏;
 *        本表为纯板级常量, 不依赖任何 WiFi 协议栈开关
 */
static const sv_bsp_wifi_default_cfg_t s_wifi_default_cfg = {
    .role        = SV_WIFI_ROLE_CFG,
    .ssid        = SV_WIFI_SSID_CFG,
    .password    = SV_WIFI_PASSWORD_CFG,
    .channel     = (sv_uint8_t)SV_WIFI_CHANNEL_CFG,
    .server_ip   = SV_WIFI_SERVER_IP_CFG,
    .server_port = (sv_uint16_t)SV_WIFI_SERVER_PORT_CFG,
    .frame_max   = (sv_uint32_t)SV_WIFI_FRAME_MAX_CFG,
};

/* ======================================================================
 * 函数实现 (Function Implementations)
 * ====================================================================== */

const sv_bsp_wifi_pin_map_t *sv_bsp_wifi_cfg_get_pin_map(void)
{
    return &s_wifi_pin_map;
}

const sv_bsp_wifi_default_cfg_t *sv_bsp_wifi_cfg_get_default_cfg(void)
{
    return &s_wifi_default_cfg;
}

