/**
 * @file app_io_out.c
 * @brief IO 输出应用层 — 通过 Server 层接口操作 GPIO 输出
 * @date 2026-11-19
 *
 * 调用链: App → Server → BSP → HAL
 * App 层只能调用 server 层 API，禁止直接调用 bsp 层。
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include <stdio.h>

#include "app_io_out.h"
#include "common_gpio.h"
#include "sv_server_io_out.h"
#include "sv_os.h"

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** @brief LCD 控制脚对应的 io_out 逻辑通道号 (物理引脚见 sv_bsp_common_cfg.h 的 SV_IO_OUT_PINx_*) */
#define APP_IO_OUT_CH_LCD_STBYB   1    /* 通道1 = PB10, STBYB: 高=退出待机, 低=待机 */
#define APP_IO_OUT_CH_LCD_BL_EN   2    /* 通道2 = PB09, 背光使能: 高=开(经 NPN+P-MOS 同相), 低=关 */

/** @brief USB 电源控制脚对应的 io_out 逻辑通道号
 *  @note 5V/3.3V/1.2V 电源轨已提前到板级 BSP_PIN_Init() 使能, 此处仅保留 USB */
#define APP_IO_OUT_CH_USB_PWR     11   /* 通道11 = PB24, USB_PWR_EN : USB供电使能, 高=供电 */

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

sv_int8_t app_io_out_init(void)
{
    sv_io_in_err_t status;

    /* 步骤1: 级联初始化 Server 层 + BSP 层 */
    if (sv_server_io_out_init() != SV_IO_IN_OK) {
        printf("APP_IO_OUT: server init failed\r\n");
        return -1;
    }

    /* 步骤2: 系统电源控制脚
       5V(PWR_CTR)/3.3V(VCC_3V3_EN)/1.2V(VCC_1V2_EN) 已提前到板级
       BSP_PIN_Init() 中使能 (SDIO 枚举之前), 此处不再重复初始化。
       仅保留 USB_PWR (板级未处理)。 */
    {
        sv_server_io_out_default_cfg_t cfg = {
            .parm = {
                .channel         = APP_IO_OUT_CH_USB_PWR,       /* 通道11: USB_PWR_EN */
                .gpio_init_level = SV_GPIO_LEVEL_HIGH,          /* USB口常供电 */
                .pull_config     = SV_GPIO_PULL_NONE,
                .out_type        = SV_GPIO_OUT_TYPE_PP,
            },
        };

        status = sv_server_io_out_channel_init(&cfg);
        if (status != SV_IO_IN_OK) {
            printf("APP_IO_OUT: USB_PWR_EN cfg failed, err=%d\r\n", status);
            return -1;
        }

        printf("APP_IO_OUT: power rails config ok\r\n");
    }

    /* WiFi 模组供电 PB58 已由板级 BSP_PIN_Init() 在 SDIO 枚举前完成上电复位,
       此处不再配置 (应用态执行太晚, 且避免重复初始化) */

    /* 步骤3: 配置 LCD 控制脚 (STBYB / BL_EN), 初始化即输出工作电平 */
    {
        sv_server_io_out_default_cfg_t cfg = {
            .parm = {
                .channel         = APP_IO_OUT_CH_LCD_STBYB,
                .gpio_init_level = SV_GPIO_LEVEL_HIGH,   /* 上电即退出待机 */
                .pull_config     = SV_GPIO_PULL_NONE,
                .out_type        = SV_GPIO_OUT_TYPE_PP,
            },
        };

        status = sv_server_io_out_channel_init(&cfg);
        if (status != SV_IO_IN_OK) {
            printf("APP_IO_OUT: STBYB cfg failed, err=%d\r\n", status);
            return -1;
        }

        cfg.parm.channel         = APP_IO_OUT_CH_LCD_BL_EN;
        cfg.parm.gpio_init_level = SV_GPIO_LEVEL_HIGH;           /* 上电即点亮背光 */
        status = sv_server_io_out_channel_init(&cfg);
        if (status != SV_IO_IN_OK) {
            printf("APP_IO_OUT: BL_EN cfg failed, err=%d\r\n", status);
            return -1;
        }

        printf("APP_IO_OUT: LCD STBYB/BL_EN config ok\r\n");
    }

    printf("APP_IO_OUT: configured\r\n");
    return 0;
}
