/**
 * @file hal_gpio_cfg.c
 * @brief SF32LB57X GPIO 引脚映射表
 * @date 2026-12-03
 * @note 57x 独立配置: 仅 PA00~PA57 (GPIOA/hwp_gpio1)，无 PA58+ / GPIOB。
 */

#include "hal_gpio.h"
#include "hal_gpio_cfg.h"

/* SF32LB57X 平台实现所需的 SDK 定义头 */
#include "bf0_hal_def.h"
#include "hpsys_pinmux.h"
#include "bf0_pin_const.h"
#include "register.h"

/* 57x 无 SPI1_DO，SPI1 MISO 功能枚举为 SPI1_DIO */
#define SV_HAL_SPI1_MISO_VAL  SPI1_DIO

/* GPIOA 58 pins: PA00~PA57 */

/*
 * 管脚复用功能表，基于 SiFli SF32LB57X pinmux 定义
 * 格式: {SV_GPIO_AF_xxx, <pin_function 值>}
 * 注: 仅包含 common_gpio.h 中已定义枚举的功能，未定义者留空预留
 */

/* SF32LB57X pinmux 映射表：专用 fsel 功能 + 已选矩阵功能 */
static const sv_gpio_alternate_func_item_t SV_GPIO_PA00_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A0 },
    { SV_GPIO_AF_SDC0_DATA_2, SD2_DIO2 },
    { SV_GPIO_AF_MCAN1_TXD, CAN1_TXD },
    { SV_GPIO_AF_I2C1_SCL, I2C1_SCL },
    { SV_GPIO_AF_ATMR1_COMP_1, ATIM1_CH1 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA01_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A1 },
    { SV_GPIO_AF_SDC0_DATA_3, SD2_DIO3 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA02_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A2 },
    { SV_GPIO_AF_SDC0_CLK, SD2_CLK },
    { SV_GPIO_AF_MCAN2_RXD, CAN2_RXD },
    { SV_GPIO_AF_UART3_RXD, USART3_RXD },
    { SV_GPIO_AF_ATMR1_COMP_1, ATIM1_CH1N },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA03_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A3 },
    { SV_GPIO_AF_SDC0_CMD, SD2_CMD },
    { SV_GPIO_AF_MCAN1_RXD, CAN1_RXD },
    { SV_GPIO_AF_ATMR1_COMP_2, ATIM1_CH2 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA04_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A4 },
    { SV_GPIO_AF_SDC0_DATA_0, SD2_DIO0 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA05_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A5 },
    { SV_GPIO_AF_SDC0_DATA_1, SD2_DIO1 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA06_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A6 },
    { SV_GPIO_AF_SDC1_DATA_2, SD1_DIO2 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA07_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A7 },
    { SV_GPIO_AF_SDC1_DATA_3, SD1_DIO3 },
    { SV_GPIO_AF_UART2_TXD, USART2_TXD },
    { SV_GPIO_AF_ATMR1_COMP_2, ATIM1_CH2N },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA08_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A8 },
    { SV_GPIO_AF_SDC1_CLK, SD1_CLK },
    { SV_GPIO_AF_UART2_RXD, USART2_RXD },
    { SV_GPIO_AF_ATMR1_COMP_3, ATIM1_CH3 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA09_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A9 },
    { SV_GPIO_AF_SDC1_CMD, SD1_CMD },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA10_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A10 },
    { SV_GPIO_AF_SDC1_DATA_0, SD1_DIO0 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA11_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A11 },
    { SV_GPIO_AF_SDC1_DATA_1, SD1_DIO1 },
    { SV_GPIO_AF_MCAN2_TXD, CAN2_TXD },
    { SV_GPIO_AF_I2C1_SDA, I2C1_SDA },
    { SV_GPIO_AF_UART3_TXD, USART3_TXD },
    { SV_GPIO_AF_ATMR1_COMP_3, ATIM1_CH3N },
    { SV_GPIO_AF_GPTMR2_COMP_2, GPTIM2_CH2 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA12_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A12 },
    { SV_GPIO_AF_SDC1_DATA_2, SD1_DIO2 },
    { SV_GPIO_AF_GPTMR1_COMP_1, GPTIM1_CH1 },
    { SV_GPIO_AF_GPTMR1_CAPT_1, GPTIM1_CH1 },
    { SV_GPIO_AF_ATMR1_COMP_4, ATIM1_CH4 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA13_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A13 },
    { SV_GPIO_AF_SDC1_DATA_3, SD1_DIO3 },
    { SV_GPIO_AF_GPTMR1_COMP_2, GPTIM1_CH2 },
    { SV_GPIO_AF_GPTMR1_CAPT_2, GPTIM1_CH2 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA14_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A14 },
    { SV_GPIO_AF_SDC1_CLK, SD1_CLK },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA15_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A15 },
    { SV_GPIO_AF_SDC1_CMD, SD1_CMD },
    { SV_GPIO_AF_GPTMR1_COMP_3, GPTIM1_CH3 },
    { SV_GPIO_AF_GPTMR1_CAPT_3, GPTIM1_CH3 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA16_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A16 },
    { SV_GPIO_AF_SDC1_DATA_0, SD1_DIO0 },
    { SV_GPIO_AF_I2C1_SDA, I2C1_SDA },
    { SV_GPIO_AF_UART2_TXD, USART2_TXD },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA17_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A17 },
    { SV_GPIO_AF_SDC1_DATA_1, SD1_DIO1 },
    { SV_GPIO_AF_I2C1_SCL, I2C1_SCL },
    { SV_GPIO_AF_UART2_RXD, USART2_RXD },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA18_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A18 },
    { SV_GPIO_AF_UART1_RXD, USART1_RXD },
    { SV_GPIO_AF_UART2_RTS, USART2_RTS },
    { SV_GPIO_AF_I2C2_SCL, I2C2_SCL },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA19_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A19 },
    { SV_GPIO_AF_UART1_TXD, USART1_TXD },
    { SV_GPIO_AF_GPTMR1_COMP_4, GPTIM1_CH4 },
    { SV_GPIO_AF_GPTMR1_CAPT_4, GPTIM1_CH4 },
    { SV_GPIO_AF_ATMR1_COMP_4, ATIM1_ETR },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA20_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A20 },
    { SV_GPIO_AF_UART3_RXD, USART3_RXD },
    { SV_GPIO_AF_UART2_CTS, USART2_CTS },
    { SV_GPIO_AF_SPI1_MOSI, SPI1_MATRIX_DI },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA21_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A21 },
    { SV_GPIO_AF_UART3_TXD, USART3_TXD },
    { SV_GPIO_AF_UART2_RTS, USART2_RTS },
    { SV_GPIO_AF_SPI1_MISO, SPI1_MATRIX_DIO },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA22_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A22 },
    { SV_GPIO_AF_SDC1_DATA_2, SD1_DIO2 },
    { SV_GPIO_AF_SDC0_DATA_2, SD2_DIO2 },
    { SV_GPIO_AF_GPTMR1_COMP_1, GPTIM1_ETR },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA23_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A23 },
    { SV_GPIO_AF_SDC1_DATA_3, SD1_DIO3 },
    { SV_GPIO_AF_SDC0_DATA_3, SD2_DIO3 },
    { SV_GPIO_AF_UART2_CTS, USART2_CTS },
    { SV_GPIO_AF_I2C2_SDA, I2C2_SDA },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA24_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A24 },
    { SV_GPIO_AF_SDC1_CLK, SD1_CLK },
    { SV_GPIO_AF_SDC0_CLK, SD2_CLK },
    { SV_GPIO_AF_SPI1_DIO, SPI1_DIO },
    { SV_GPIO_AF_RGB0_R_0, LCDC1_DPI_R0 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA25_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A25 },
    { SV_GPIO_AF_SDC1_CMD, SD1_CMD },
    { SV_GPIO_AF_SDC0_CMD, SD2_CMD },
    { SV_GPIO_AF_SPI1_MOSI, SPI1_DI },
    { SV_GPIO_AF_GPTMR2_COMP_1, GPTIM2_CH1 },
    { SV_GPIO_AF_GPTMR2_CAPT_1, GPTIM2_CH1 },
    { SV_GPIO_AF_RGB0_R_1, LCDC1_DPI_R1 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA26_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A26 },
    { SV_GPIO_AF_SDC1_DATA_0, SD1_DIO0 },
    { SV_GPIO_AF_SDC0_DATA_0, SD2_DIO0 },
    { SV_GPIO_AF_GPTMR2_COMP_2, GPTIM2_CH2 },
    { SV_GPIO_AF_GPTMR2_CAPT_2, GPTIM2_CH2 },
    { SV_GPIO_AF_RGB0_R_2, LCDC1_DPI_R2 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA27_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A27 },
    { SV_GPIO_AF_SDC1_DATA_1, SD1_DIO1 },
    { SV_GPIO_AF_SDC0_DATA_1, SD2_DIO1 },
    { SV_GPIO_AF_GPTMR2_COMP_3, GPTIM2_CH3 },
    { SV_GPIO_AF_GPTMR2_CAPT_3, GPTIM2_CH3 },
    { SV_GPIO_AF_RGB0_R_3, LCDC1_DPI_R3 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA28_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A28 },
    { SV_GPIO_AF_SDC0_DATA_2, SD2_DIO2 },
    { SV_GPIO_AF_UART2_TXD, USART2_TXD },
    { SV_GPIO_AF_I2C2_SCL, I2C2_SCL },
    { SV_GPIO_AF_SPI1_SCLK, SPI1_CLK },
    { SV_GPIO_AF_RGB0_R_4, LCDC1_DPI_R4 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA29_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A29 },
    { SV_GPIO_AF_SDC0_DATA_3, SD2_DIO3 },
    { SV_GPIO_AF_UART2_RXD, USART2_RXD },
    { SV_GPIO_AF_I2C2_SDA, I2C2_SDA },
    { SV_GPIO_AF_SPI1_CS_0, SPI1_CS },
    { SV_GPIO_AF_RGB0_R_5, LCDC1_DPI_R5 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA30_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A30 },
    { SV_GPIO_AF_SDC0_CLK, SD2_CLK },
    { SV_GPIO_AF_RGB0_R_6, LCDC1_DPI_R6 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA31_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A31 },
    { SV_GPIO_AF_SDC0_CMD, SD2_CMD },
    { SV_GPIO_AF_UART1_TXD, USART1_TXD },
    { SV_GPIO_AF_I2C3_SCL, I2C3_SCL },
    { SV_GPIO_AF_RGB0_R_7, LCDC1_DPI_R7 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA32_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A32 },
    { SV_GPIO_AF_SDC0_DATA_0, SD2_DIO0 },
    { SV_GPIO_AF_UART1_RXD, USART1_RXD },
    { SV_GPIO_AF_I2C3_SDA, I2C3_SDA },
    { SV_GPIO_AF_RGB0_G_0, LCDC1_DPI_G0 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA33_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A33 },
    { SV_GPIO_AF_SDC0_DATA_1, SD2_DIO1 },
    { SV_GPIO_AF_UART2_CTS, USART2_CTS },
    { SV_GPIO_AF_RGB0_G_1, LCDC1_DPI_G1 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA34_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A34 },
    { SV_GPIO_AF_UART2_RTS, USART2_RTS },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA35_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A35 },
    { SV_GPIO_AF_UART3_CTS, USART3_CTS },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA36_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A36 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA37_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A37 },
    { SV_GPIO_AF_SDC1_DATA_2, SD1_DIO2 },
    { SV_GPIO_AF_SPI2_DIO, SPI2_DIO },
    { SV_GPIO_AF_RGB0_G_2, LCDC1_DPI_G2 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA38_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A38 },
    { SV_GPIO_AF_SDC1_DATA_3, SD1_DIO3 },
    { SV_GPIO_AF_SPI2_MOSI, SPI2_DI },
    { SV_GPIO_AF_RGB0_G_3, LCDC1_DPI_G3 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA39_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A39 },
    { SV_GPIO_AF_SDC1_CLK, SD1_CLK },
    { SV_GPIO_AF_SPI2_SCLK, SPI2_CLK },
    { SV_GPIO_AF_RGB0_G_4, LCDC1_DPI_G4 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA40_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A40 },
    { SV_GPIO_AF_SDC1_CMD, SD1_CMD },
    { SV_GPIO_AF_SPI2_CS_0, SPI2_CS },
    { SV_GPIO_AF_RGB0_G_5, LCDC1_DPI_G5 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA41_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A41 },
    { SV_GPIO_AF_SDC1_DATA_0, SD1_DIO0 },
    { SV_GPIO_AF_UART3_RTS, USART3_RTS },
    { SV_GPIO_AF_RGB0_G_6, LCDC1_DPI_G6 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA42_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A42 },
    { SV_GPIO_AF_SDC1_DATA_1, SD1_DIO1 },
    { SV_GPIO_AF_GPTMR2_COMP_4, GPTIM2_CH4 },
    { SV_GPIO_AF_GPTMR2_CAPT_4, GPTIM2_CH4 },
    { SV_GPIO_AF_RGB0_G_7, LCDC1_DPI_G7 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA43_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A43 },
    { SV_GPIO_AF_RGB0_B_0, LCDC1_DPI_B0 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA44_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A44 },
    { SV_GPIO_AF_RGB0_B_1, LCDC1_DPI_B1 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA45_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A45 },
    { SV_GPIO_AF_SDC0_DATA_2, SD2_DIO2 },
    { SV_GPIO_AF_RGB0_B_2, LCDC1_DPI_B2 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA46_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A46 },
    { SV_GPIO_AF_SDC0_DATA_3, SD2_DIO3 },
    { SV_GPIO_AF_RGB0_B_6, LCDC1_DPI_B6 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA47_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A47 },
    { SV_GPIO_AF_SDC0_CLK, SD2_CLK },
    { SV_GPIO_AF_RGB0_B_7, LCDC1_DPI_B7 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA48_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A48 },
    { SV_GPIO_AF_SDC0_CMD, SD2_CMD },
    { SV_GPIO_AF_RGB0_CLK, LCDC1_DPI_CLK },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA49_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A49 },
    { SV_GPIO_AF_SDC0_DATA_0, SD2_DIO0 },
    { SV_GPIO_AF_GPTMR1_COMP_1, GPTIM1_CH1 },
    { SV_GPIO_AF_GPTMR1_CAPT_1, GPTIM1_CH1 },
    { SV_GPIO_AF_RGB0_HSYNC, LCDC1_DPI_HSYNC },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA50_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A50 },
    { SV_GPIO_AF_SDC0_DATA_1, SD2_DIO1 },
    { SV_GPIO_AF_RGB0_EN, LCDC1_DPI_DE },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA51_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A51 },
    { SV_GPIO_AF_GPTMR1_COMP_2, GPTIM1_CH2 },
    { SV_GPIO_AF_GPTMR1_CAPT_2, GPTIM1_CH2 },
    { SV_GPIO_AF_RGB0_VSYNC, LCDC1_DPI_VSYNC },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA52_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A52 },
    { SV_GPIO_AF_GPTMR1_COMP_3, GPTIM1_CH3 },
    { SV_GPIO_AF_GPTMR1_CAPT_3, GPTIM1_CH3 },
    { SV_GPIO_AF_RGB0_B_3, LCDC1_DPI_B3 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA53_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A53 },
    { SV_GPIO_AF_RGB0_B_4, LCDC1_DPI_B4 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA54_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A54 },
    { SV_GPIO_AF_SPI1_MISO, SPI1_MATRIX_DIO },
    { SV_GPIO_AF_RGB0_B_5, LCDC1_DPI_B5 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA55_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A55 },
    { SV_GPIO_AF_GPTMR1_COMP_4, GPTIM1_CH4 },
    { SV_GPIO_AF_GPTMR1_CAPT_4, GPTIM1_CH4 },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA56_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A56 },
    { SV_GPIO_AF_SPI1_SCLK, SPI1_MATRIX_CLK },
};

static const sv_gpio_alternate_func_item_t SV_GPIO_PA57_FUNC[] = {
    { SV_GPIO_AF_GPIO, GPIO_A57 },
    { SV_GPIO_AF_SPI1_MOSI, SPI1_MATRIX_DI },
};

static const hal_gpio_map_t s_hal_gpio_map[] = {
    {0, PAD_PA00, hwp_gpio1, 0, 0, sizeof(SV_GPIO_PA00_FUNC)/sizeof(SV_GPIO_PA00_FUNC[0]), SV_GPIO_PA00_FUNC},
    {1, PAD_PA01, hwp_gpio1, 0, 1, sizeof(SV_GPIO_PA01_FUNC)/sizeof(SV_GPIO_PA01_FUNC[0]), SV_GPIO_PA01_FUNC},
    {2, PAD_PA02, hwp_gpio1, 0, 2, sizeof(SV_GPIO_PA02_FUNC)/sizeof(SV_GPIO_PA02_FUNC[0]), SV_GPIO_PA02_FUNC},
    {3, PAD_PA03, hwp_gpio1, 0, 3, sizeof(SV_GPIO_PA03_FUNC)/sizeof(SV_GPIO_PA03_FUNC[0]), SV_GPIO_PA03_FUNC},
    {4, PAD_PA04, hwp_gpio1, 0, 4, sizeof(SV_GPIO_PA04_FUNC)/sizeof(SV_GPIO_PA04_FUNC[0]), SV_GPIO_PA04_FUNC},
    {5, PAD_PA05, hwp_gpio1, 0, 5, sizeof(SV_GPIO_PA05_FUNC)/sizeof(SV_GPIO_PA05_FUNC[0]), SV_GPIO_PA05_FUNC},
    {6, PAD_PA06, hwp_gpio1, 0, 6, sizeof(SV_GPIO_PA06_FUNC)/sizeof(SV_GPIO_PA06_FUNC[0]), SV_GPIO_PA06_FUNC},
    {7, PAD_PA07, hwp_gpio1, 0, 7, sizeof(SV_GPIO_PA07_FUNC)/sizeof(SV_GPIO_PA07_FUNC[0]), SV_GPIO_PA07_FUNC},
    {8, PAD_PA08, hwp_gpio1, 0, 8, sizeof(SV_GPIO_PA08_FUNC)/sizeof(SV_GPIO_PA08_FUNC[0]), SV_GPIO_PA08_FUNC},
    {9, PAD_PA09, hwp_gpio1, 0, 9, sizeof(SV_GPIO_PA09_FUNC)/sizeof(SV_GPIO_PA09_FUNC[0]), SV_GPIO_PA09_FUNC},
    {10, PAD_PA10, hwp_gpio1, 0, 10, sizeof(SV_GPIO_PA10_FUNC)/sizeof(SV_GPIO_PA10_FUNC[0]), SV_GPIO_PA10_FUNC},
    {11, PAD_PA11, hwp_gpio1, 0, 11, sizeof(SV_GPIO_PA11_FUNC)/sizeof(SV_GPIO_PA11_FUNC[0]), SV_GPIO_PA11_FUNC},
    {12, PAD_PA12, hwp_gpio1, 0, 12, sizeof(SV_GPIO_PA12_FUNC)/sizeof(SV_GPIO_PA12_FUNC[0]), SV_GPIO_PA12_FUNC},
    {13, PAD_PA13, hwp_gpio1, 0, 13, sizeof(SV_GPIO_PA13_FUNC)/sizeof(SV_GPIO_PA13_FUNC[0]), SV_GPIO_PA13_FUNC},
    {14, PAD_PA14, hwp_gpio1, 0, 14, sizeof(SV_GPIO_PA14_FUNC)/sizeof(SV_GPIO_PA14_FUNC[0]), SV_GPIO_PA14_FUNC},
    {15, PAD_PA15, hwp_gpio1, 0, 15, sizeof(SV_GPIO_PA15_FUNC)/sizeof(SV_GPIO_PA15_FUNC[0]), SV_GPIO_PA15_FUNC},
    {16, PAD_PA16, hwp_gpio1, 0, 16, sizeof(SV_GPIO_PA16_FUNC)/sizeof(SV_GPIO_PA16_FUNC[0]), SV_GPIO_PA16_FUNC},
    {17, PAD_PA17, hwp_gpio1, 0, 17, sizeof(SV_GPIO_PA17_FUNC)/sizeof(SV_GPIO_PA17_FUNC[0]), SV_GPIO_PA17_FUNC},
    {18, PAD_PA18, hwp_gpio1, 0, 18, sizeof(SV_GPIO_PA18_FUNC)/sizeof(SV_GPIO_PA18_FUNC[0]), SV_GPIO_PA18_FUNC},
    {19, PAD_PA19, hwp_gpio1, 0, 19, sizeof(SV_GPIO_PA19_FUNC)/sizeof(SV_GPIO_PA19_FUNC[0]), SV_GPIO_PA19_FUNC},
    {20, PAD_PA20, hwp_gpio1, 0, 20, sizeof(SV_GPIO_PA20_FUNC)/sizeof(SV_GPIO_PA20_FUNC[0]), SV_GPIO_PA20_FUNC},
    {21, PAD_PA21, hwp_gpio1, 0, 21, sizeof(SV_GPIO_PA21_FUNC)/sizeof(SV_GPIO_PA21_FUNC[0]), SV_GPIO_PA21_FUNC},
    {22, PAD_PA22, hwp_gpio1, 0, 22, sizeof(SV_GPIO_PA22_FUNC)/sizeof(SV_GPIO_PA22_FUNC[0]), SV_GPIO_PA22_FUNC},
    {23, PAD_PA23, hwp_gpio1, 0, 23, sizeof(SV_GPIO_PA23_FUNC)/sizeof(SV_GPIO_PA23_FUNC[0]), SV_GPIO_PA23_FUNC},
    {24, PAD_PA24, hwp_gpio1, 0, 24, sizeof(SV_GPIO_PA24_FUNC)/sizeof(SV_GPIO_PA24_FUNC[0]), SV_GPIO_PA24_FUNC},
    {25, PAD_PA25, hwp_gpio1, 0, 25, sizeof(SV_GPIO_PA25_FUNC)/sizeof(SV_GPIO_PA25_FUNC[0]), SV_GPIO_PA25_FUNC},
    {26, PAD_PA26, hwp_gpio1, 0, 26, sizeof(SV_GPIO_PA26_FUNC)/sizeof(SV_GPIO_PA26_FUNC[0]), SV_GPIO_PA26_FUNC},
    {27, PAD_PA27, hwp_gpio1, 0, 27, sizeof(SV_GPIO_PA27_FUNC)/sizeof(SV_GPIO_PA27_FUNC[0]), SV_GPIO_PA27_FUNC},
    {28, PAD_PA28, hwp_gpio1, 0, 28, sizeof(SV_GPIO_PA28_FUNC)/sizeof(SV_GPIO_PA28_FUNC[0]), SV_GPIO_PA28_FUNC},
    {29, PAD_PA29, hwp_gpio1, 0, 29, sizeof(SV_GPIO_PA29_FUNC)/sizeof(SV_GPIO_PA29_FUNC[0]), SV_GPIO_PA29_FUNC},
    {30, PAD_PA30, hwp_gpio1, 0, 30, sizeof(SV_GPIO_PA30_FUNC)/sizeof(SV_GPIO_PA30_FUNC[0]), SV_GPIO_PA30_FUNC},
    {31, PAD_PA31, hwp_gpio1, 0, 31, sizeof(SV_GPIO_PA31_FUNC)/sizeof(SV_GPIO_PA31_FUNC[0]), SV_GPIO_PA31_FUNC},
    {32, PAD_PA32, hwp_gpio1, 0, 32, sizeof(SV_GPIO_PA32_FUNC)/sizeof(SV_GPIO_PA32_FUNC[0]), SV_GPIO_PA32_FUNC},
    {33, PAD_PA33, hwp_gpio1, 0, 33, sizeof(SV_GPIO_PA33_FUNC)/sizeof(SV_GPIO_PA33_FUNC[0]), SV_GPIO_PA33_FUNC},
    {34, PAD_PA34, hwp_gpio1, 0, 34, sizeof(SV_GPIO_PA34_FUNC)/sizeof(SV_GPIO_PA34_FUNC[0]), SV_GPIO_PA34_FUNC},
    {35, PAD_PA35, hwp_gpio1, 0, 35, sizeof(SV_GPIO_PA35_FUNC)/sizeof(SV_GPIO_PA35_FUNC[0]), SV_GPIO_PA35_FUNC},
    {36, PAD_PA36, hwp_gpio1, 0, 36, sizeof(SV_GPIO_PA36_FUNC)/sizeof(SV_GPIO_PA36_FUNC[0]), SV_GPIO_PA36_FUNC},
    {37, PAD_PA37, hwp_gpio1, 0, 37, sizeof(SV_GPIO_PA37_FUNC)/sizeof(SV_GPIO_PA37_FUNC[0]), SV_GPIO_PA37_FUNC},
    {38, PAD_PA38, hwp_gpio1, 0, 38, sizeof(SV_GPIO_PA38_FUNC)/sizeof(SV_GPIO_PA38_FUNC[0]), SV_GPIO_PA38_FUNC},
    {39, PAD_PA39, hwp_gpio1, 0, 39, sizeof(SV_GPIO_PA39_FUNC)/sizeof(SV_GPIO_PA39_FUNC[0]), SV_GPIO_PA39_FUNC},
    {40, PAD_PA40, hwp_gpio1, 0, 40, sizeof(SV_GPIO_PA40_FUNC)/sizeof(SV_GPIO_PA40_FUNC[0]), SV_GPIO_PA40_FUNC},
    {41, PAD_PA41, hwp_gpio1, 0, 41, sizeof(SV_GPIO_PA41_FUNC)/sizeof(SV_GPIO_PA41_FUNC[0]), SV_GPIO_PA41_FUNC},
    {42, PAD_PA42, hwp_gpio1, 0, 42, sizeof(SV_GPIO_PA42_FUNC)/sizeof(SV_GPIO_PA42_FUNC[0]), SV_GPIO_PA42_FUNC},
    {43, PAD_PA43, hwp_gpio1, 0, 43, sizeof(SV_GPIO_PA43_FUNC)/sizeof(SV_GPIO_PA43_FUNC[0]), SV_GPIO_PA43_FUNC},
    {44, PAD_PA44, hwp_gpio1, 0, 44, sizeof(SV_GPIO_PA44_FUNC)/sizeof(SV_GPIO_PA44_FUNC[0]), SV_GPIO_PA44_FUNC},
    {45, PAD_PA45, hwp_gpio1, 0, 45, sizeof(SV_GPIO_PA45_FUNC)/sizeof(SV_GPIO_PA45_FUNC[0]), SV_GPIO_PA45_FUNC},
    {46, PAD_PA46, hwp_gpio1, 0, 46, sizeof(SV_GPIO_PA46_FUNC)/sizeof(SV_GPIO_PA46_FUNC[0]), SV_GPIO_PA46_FUNC},
    {47, PAD_PA47, hwp_gpio1, 0, 47, sizeof(SV_GPIO_PA47_FUNC)/sizeof(SV_GPIO_PA47_FUNC[0]), SV_GPIO_PA47_FUNC},
    {48, PAD_PA48, hwp_gpio1, 0, 48, sizeof(SV_GPIO_PA48_FUNC)/sizeof(SV_GPIO_PA48_FUNC[0]), SV_GPIO_PA48_FUNC},
    {49, PAD_PA49, hwp_gpio1, 0, 49, sizeof(SV_GPIO_PA49_FUNC)/sizeof(SV_GPIO_PA49_FUNC[0]), SV_GPIO_PA49_FUNC},
    {50, PAD_PA50, hwp_gpio1, 0, 50, sizeof(SV_GPIO_PA50_FUNC)/sizeof(SV_GPIO_PA50_FUNC[0]), SV_GPIO_PA50_FUNC},
    {51, PAD_PA51, hwp_gpio1, 0, 51, sizeof(SV_GPIO_PA51_FUNC)/sizeof(SV_GPIO_PA51_FUNC[0]), SV_GPIO_PA51_FUNC},
    {52, PAD_PA52, hwp_gpio1, 0, 52, sizeof(SV_GPIO_PA52_FUNC)/sizeof(SV_GPIO_PA52_FUNC[0]), SV_GPIO_PA52_FUNC},
    {53, PAD_PA53, hwp_gpio1, 0, 53, sizeof(SV_GPIO_PA53_FUNC)/sizeof(SV_GPIO_PA53_FUNC[0]), SV_GPIO_PA53_FUNC},
    {54, PAD_PA54, hwp_gpio1, 0, 54, sizeof(SV_GPIO_PA54_FUNC)/sizeof(SV_GPIO_PA54_FUNC[0]), SV_GPIO_PA54_FUNC},
    {55, PAD_PA55, hwp_gpio1, 0, 55, sizeof(SV_GPIO_PA55_FUNC)/sizeof(SV_GPIO_PA55_FUNC[0]), SV_GPIO_PA55_FUNC},
    {56, PAD_PA56, hwp_gpio1, 0, 56, sizeof(SV_GPIO_PA56_FUNC)/sizeof(SV_GPIO_PA56_FUNC[0]), SV_GPIO_PA56_FUNC},
    {57, PAD_PA57, hwp_gpio1, 0, 57, sizeof(SV_GPIO_PA57_FUNC)/sizeof(SV_GPIO_PA57_FUNC[0]), SV_GPIO_PA57_FUNC},
};


#define IO_IN_PIN_MAP_SIZE  (sizeof(s_hal_gpio_map) / sizeof(s_hal_gpio_map[0]))
#define SV_HAL_GPIO_CFG_INVALID_U8   (0xFFU)
#define SV_HAL_GPIO_CFG_INVALID_U16  (0xFFFFU)

/** @brief 复用功能查表日志开关: 1=匹配成功后打印, 0=关闭 */
#define SV_HAL_GPIO_CFG_DEBUG  (1)

/** @brief 判断映射表索引是否合法 */
static sv_bool_t sv_hal_gpio_cfg_index_valid(const sv_uint32_t index)
{
    return (index < IO_IN_PIN_MAP_SIZE) ? SV_TRUE : SV_FALSE;
}

sv_uint8_t hal_gpio_get_pin_max(void)
{
    return (sv_uint8_t)IO_IN_PIN_MAP_SIZE;
}

sv_uint8_t hal_gpio_get_pin_number(const sv_uint32_t pin)
{
    if (!sv_hal_gpio_cfg_index_valid(pin)) {
        return SV_HAL_GPIO_CFG_INVALID_U8;
    }

    return (sv_uint8_t)s_hal_gpio_map[pin].pin_id;
}

sv_uint16_t hal_gpio_get_pin_reg(const sv_uint32_t pin)
{
    if (!sv_hal_gpio_cfg_index_valid(pin)) {
        return SV_HAL_GPIO_CFG_INVALID_U16;
    }

    return (sv_uint16_t)s_hal_gpio_map[pin].gpio_reg;
}

void *hal_gpio_get_pin_conter_type(const sv_uint32_t pin)
{
    if (!sv_hal_gpio_cfg_index_valid(pin)) {
        return SV_NULL;
    }

    return s_hal_gpio_map[pin].gpio_conter_type;
}

sv_uint8_t hal_gpio_get_pin_group(const sv_uint32_t pin)
{
    if (!sv_hal_gpio_cfg_index_valid(pin)) {
        return SV_HAL_GPIO_CFG_INVALID_U8;
    }

    return (sv_uint8_t)s_hal_gpio_map[pin].gpio_pin_group;
}

sv_uint8_t hal_gpio_get_gpio_pin_number(const sv_uint32_t pin)
{
    if (!sv_hal_gpio_cfg_index_valid(pin)) {
        return SV_HAL_GPIO_CFG_INVALID_U8;
    }

    return (sv_uint8_t)s_hal_gpio_map[pin].gpio_pin_number;
}

sv_int8_t hal_gpio_get_fun_ctl_config(const sv_uint32_t *pin,
                                      sv_gpio_alternate_func_t alternate_func,
                                      sv_uint16_t *alt_num)
{
    sv_uint32_t i;
    sv_uint32_t pin_number;
    const hal_gpio_map_t *pin_map;

    if ((pin == SV_NULL) || (alt_num == SV_NULL)) {
        return -1;
    }

    pin_number = *pin;
    if (!sv_hal_gpio_cfg_index_valid(pin_number)) {
        return -1;
    }

    pin_map = &s_hal_gpio_map[pin_number];
    for (i = 0U; i < pin_map->item_count; ++i) {
        if (alternate_func == pin_map->func_items[i].func) {
            *alt_num = pin_map->func_items[i].alt_num;
#if SV_HAL_GPIO_CFG_DEBUG
            SV_LOG_INFO("[HAL_GPIO_CFG] found: pin=%u, func=%u, alt=%u",
                        (unsigned int)pin_number,
                        (unsigned int)alternate_func,
                        (unsigned int)(*alt_num));
#endif
            return 0;
        }
    }

    return 0;
}
