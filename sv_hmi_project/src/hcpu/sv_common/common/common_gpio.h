/**
 * @file common_gpio.h
 * @brief GPIO 通用层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 *
 * @note 本文件存放 GPIO/IO 跨层共享类型 (无 server/bsp/hal 前缀)。
 *       HAL / BSP / Server 各层均直接使用这些统一定义。
 */

#ifndef COMMON_GPIO_H
#define COMMON_GPIO_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_COMMON_GPIO extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief GPIO引脚有效状态(统一定义)
 */
typedef enum
{
 SV_GPIO_IN_INVALID = 0,        /* 输入无效 */
 SV_GPIO_IN_VALID = 1           /* 输入有效 */
}sv_gpio_in_state_t;

/**
 * @brief GPIO引脚电平状态(统一定义)
 */
typedef enum {
    SV_GPIO_LEVEL_LOW = 0,        /* 低电平 */
    SV_GPIO_LEVEL_HIGH = 1        /* 高电平 */
} sv_gpio_level_t;

/**
 * @brief GPIO复用功能编号(统一定义)
 */
typedef enum {
    /* 通用功能 */
    SV_GPIO_AF_GPIO = 0,
    
    /* GPTMR0 定时器功能 */
    SV_GPIO_AF_GPTMR0_COMP_0,
    SV_GPIO_AF_GPTMR0_COMP_1,
    SV_GPIO_AF_GPTMR0_COMP_2,
    SV_GPIO_AF_GPTMR0_COMP_3,
    SV_GPIO_AF_GPTMR0_COMP_4,
    SV_GPIO_AF_GPTMR0_COMP_5,
    SV_GPIO_AF_GPTMR0_COMP_6,
    SV_GPIO_AF_GPTMR0_COMP_7,
    SV_GPIO_AF_GPTMR0_COMP_8,
    SV_GPIO_AF_GPTMR0_CAPT_0,
    SV_GPIO_AF_GPTMR0_CAPT_1,
    SV_GPIO_AF_GPTMR0_CAPT_2,
    SV_GPIO_AF_GPTMR0_CAPT_3,
    SV_GPIO_AF_GPTMR0_CAPT_4,
    SV_GPIO_AF_GPTMR0_CAPT_5,
    SV_GPIO_AF_GPTMR0_CAPT_6,
    SV_GPIO_AF_GPTMR0_CAPT_7,
    SV_GPIO_AF_GPTMR0_CAPT_8,
    
    /* GPTMR1 定时器功能 */
    SV_GPIO_AF_GPTMR1_COMP_0,
    SV_GPIO_AF_GPTMR1_COMP_1,
    SV_GPIO_AF_GPTMR1_COMP_2,
    SV_GPIO_AF_GPTMR1_COMP_3,
    SV_GPIO_AF_GPTMR1_COMP_4,
    SV_GPIO_AF_GPTMR1_COMP_5,
    SV_GPIO_AF_GPTMR1_COMP_6,
    SV_GPIO_AF_GPTMR1_COMP_7,
    SV_GPIO_AF_GPTMR1_COMP_8,
    SV_GPIO_AF_GPTMR1_CAPT_0,
    SV_GPIO_AF_GPTMR1_CAPT_1,
    SV_GPIO_AF_GPTMR1_CAPT_2,
    SV_GPIO_AF_GPTMR1_CAPT_3,
    SV_GPIO_AF_GPTMR1_CAPT_4,
    SV_GPIO_AF_GPTMR1_CAPT_5,
    SV_GPIO_AF_GPTMR1_CAPT_6,
    SV_GPIO_AF_GPTMR1_CAPT_7,
    SV_GPIO_AF_GPTMR1_CAPT_8,
    
    /* GPTMR2 定时器功能 */
    SV_GPIO_AF_GPTMR2_COMP_0,
    SV_GPIO_AF_GPTMR2_COMP_1,
    SV_GPIO_AF_GPTMR2_COMP_2,
    SV_GPIO_AF_GPTMR2_COMP_3,
    SV_GPIO_AF_GPTMR2_COMP_4,
    SV_GPIO_AF_GPTMR2_COMP_5,
    SV_GPIO_AF_GPTMR2_COMP_6,
    SV_GPIO_AF_GPTMR2_COMP_7,
    SV_GPIO_AF_GPTMR2_COMP_8,
    SV_GPIO_AF_GPTMR2_CAPT_0,
    SV_GPIO_AF_GPTMR2_CAPT_1,
    SV_GPIO_AF_GPTMR2_CAPT_2,
    SV_GPIO_AF_GPTMR2_CAPT_3,
    SV_GPIO_AF_GPTMR2_CAPT_4,
    SV_GPIO_AF_GPTMR2_CAPT_5,
    SV_GPIO_AF_GPTMR2_CAPT_6,
    SV_GPIO_AF_GPTMR2_CAPT_7,
    SV_GPIO_AF_GPTMR2_CAPT_8,
    
    /* GPTMR3 定时器功能 */
    SV_GPIO_AF_GPTMR3_COMP_0,
    SV_GPIO_AF_GPTMR3_COMP_1,
    SV_GPIO_AF_GPTMR3_COMP_2,
    SV_GPIO_AF_GPTMR3_COMP_3,
    SV_GPIO_AF_GPTMR3_COMP_4,
    SV_GPIO_AF_GPTMR3_COMP_5,
    SV_GPIO_AF_GPTMR3_COMP_6,
    SV_GPIO_AF_GPTMR3_COMP_7,
    SV_GPIO_AF_GPTMR3_COMP_8,
    SV_GPIO_AF_GPTMR3_CAPT_0,
    SV_GPIO_AF_GPTMR3_CAPT_1,
    SV_GPIO_AF_GPTMR3_CAPT_2,
    SV_GPIO_AF_GPTMR3_CAPT_3,
    SV_GPIO_AF_GPTMR3_CAPT_4,
    SV_GPIO_AF_GPTMR3_CAPT_5,
    SV_GPIO_AF_GPTMR3_CAPT_6,
    SV_GPIO_AF_GPTMR3_CAPT_7,
    SV_GPIO_AF_GPTMR3_CAPT_8,
    
    /* GPTMR4 定时器功能 */
    SV_GPIO_AF_GPTMR4_COMP_0,
    SV_GPIO_AF_GPTMR4_COMP_1,
    SV_GPIO_AF_GPTMR4_COMP_2,
    SV_GPIO_AF_GPTMR4_COMP_3,
    SV_GPIO_AF_GPTMR4_COMP_4,
    SV_GPIO_AF_GPTMR4_COMP_5,
    SV_GPIO_AF_GPTMR4_COMP_6,
    SV_GPIO_AF_GPTMR4_COMP_7,
    SV_GPIO_AF_GPTMR4_COMP_8,
    SV_GPIO_AF_GPTMR4_CAPT_0,
    SV_GPIO_AF_GPTMR4_CAPT_1,
    SV_GPIO_AF_GPTMR4_CAPT_2,
    SV_GPIO_AF_GPTMR4_CAPT_3,
    SV_GPIO_AF_GPTMR4_CAPT_4,
    SV_GPIO_AF_GPTMR4_CAPT_5,
    SV_GPIO_AF_GPTMR4_CAPT_6,
    SV_GPIO_AF_GPTMR4_CAPT_7,
    SV_GPIO_AF_GPTMR4_CAPT_8,
    
    /* GPTMR5 定时器功能 */
    SV_GPIO_AF_GPTMR5_COMP_0,
    SV_GPIO_AF_GPTMR5_COMP_1,
    SV_GPIO_AF_GPTMR5_COMP_2,
    SV_GPIO_AF_GPTMR5_COMP_3,
    SV_GPIO_AF_GPTMR5_COMP_4,
    SV_GPIO_AF_GPTMR5_COMP_5,
    SV_GPIO_AF_GPTMR5_COMP_6,
    SV_GPIO_AF_GPTMR5_COMP_7,
    SV_GPIO_AF_GPTMR5_COMP_8,
    SV_GPIO_AF_GPTMR5_CAPT_0,
    SV_GPIO_AF_GPTMR5_CAPT_1,
    SV_GPIO_AF_GPTMR5_CAPT_2,
    SV_GPIO_AF_GPTMR5_CAPT_3,
    SV_GPIO_AF_GPTMR5_CAPT_4,
    SV_GPIO_AF_GPTMR5_CAPT_5,
    SV_GPIO_AF_GPTMR5_CAPT_6,
    SV_GPIO_AF_GPTMR5_CAPT_7,
    SV_GPIO_AF_GPTMR5_CAPT_8,
    
    /* GPTMR6 定时器功能 */
    SV_GPIO_AF_GPTMR6_COMP_0,
    SV_GPIO_AF_GPTMR6_COMP_1,
    SV_GPIO_AF_GPTMR6_COMP_2,
    SV_GPIO_AF_GPTMR6_COMP_3,
    SV_GPIO_AF_GPTMR6_COMP_4,
    SV_GPIO_AF_GPTMR6_COMP_5,
    SV_GPIO_AF_GPTMR6_COMP_6,
    SV_GPIO_AF_GPTMR6_COMP_7,
    SV_GPIO_AF_GPTMR6_COMP_8,
    SV_GPIO_AF_GPTMR6_CAPT_0,
    SV_GPIO_AF_GPTMR6_CAPT_1,
    SV_GPIO_AF_GPTMR6_CAPT_2,
    SV_GPIO_AF_GPTMR6_CAPT_3,
    SV_GPIO_AF_GPTMR6_CAPT_4,
    SV_GPIO_AF_GPTMR6_CAPT_5,
    SV_GPIO_AF_GPTMR6_CAPT_6,
    SV_GPIO_AF_GPTMR6_CAPT_7,
    SV_GPIO_AF_GPTMR6_CAPT_8,
    
    /* GPTMR7 定时器功能 */
    SV_GPIO_AF_GPTMR7_COMP_0,
    SV_GPIO_AF_GPTMR7_COMP_1,
    SV_GPIO_AF_GPTMR7_COMP_2,
    SV_GPIO_AF_GPTMR7_COMP_3,
    SV_GPIO_AF_GPTMR7_COMP_4,
    SV_GPIO_AF_GPTMR7_COMP_5,
    SV_GPIO_AF_GPTMR7_COMP_6,
    SV_GPIO_AF_GPTMR7_COMP_7,
    SV_GPIO_AF_GPTMR7_COMP_8,
    SV_GPIO_AF_GPTMR7_CAPT_0,
    SV_GPIO_AF_GPTMR7_CAPT_1,
    SV_GPIO_AF_GPTMR7_CAPT_2,
    SV_GPIO_AF_GPTMR7_CAPT_3,
    SV_GPIO_AF_GPTMR7_CAPT_4,
    SV_GPIO_AF_GPTMR7_CAPT_5,
    SV_GPIO_AF_GPTMR7_CAPT_6,
    SV_GPIO_AF_GPTMR7_CAPT_7,
    SV_GPIO_AF_GPTMR7_CAPT_8,
    
    /* BTMR0 定时器功能 */
    SV_GPIO_AF_BTMR0_COMP_0,
    SV_GPIO_AF_BTMR0_COMP_1,
    SV_GPIO_AF_BTMR0_COMP_2,
    SV_GPIO_AF_BTMR0_COMP_3,
    SV_GPIO_AF_BTMRR0_CAPT_0,
    SV_GPIO_AF_BTMR0_CAPT_1,
    SV_GPIO_AF_BTMR0_CAPT_2,
    SV_GPIO_AF_BTMR0_CAPT_3,
    
    /* BTMR1 定时器功能 */
    SV_GPIO_AF_BTMR1_COMP_0,
    SV_GPIO_AF_BTMR1_COMP_1,
    SV_GPIO_AF_BTMR1_COMP_2,
    SV_GPIO_AF_BTMR1_COMP_3,
    SV_GPIO_AF_BTMRR1_CAPT_0,
    SV_GPIO_AF_BTMR1_CAPT_1,
    SV_GPIO_AF_BTMR1_CAPT_2,
    SV_GPIO_AF_BTMR1_CAPT_3,
    
    /* ATMR0 定时器功能 */
    SV_GPIO_AF_ATMR0_COMP_0,
    SV_GPIO_AF_ATMR0_COMP_1,
    SV_GPIO_AF_ATMR0_COMP_2,
    SV_GPIO_AF_ATMR0_COMP_3,
    SV_GPIO_AF_ATMR0_COMP_4,
    SV_GPIO_AF_ATMR0_CAPT_0,
    SV_GPIO_AF_ATMR0_CAPT_1,
    SV_GPIO_AF_ATMR0_CAPT_2,
    SV_GPIO_AF_ATMR0_CAPT_3,
    SV_GPIO_AF_ATMR0_CAPT_4,
    
    /* ATMR1 定时器功能 */
    SV_GPIO_AF_ATMR1_COMP_0,
    SV_GPIO_AF_ATMR1_COMP_1,
    SV_GPIO_AF_ATMR1_COMP_2,
    SV_GPIO_AF_ATMR1_COMP_3,
    SV_GPIO_AF_ATMR1_COMP_4,
    SV_GPIO_AF_ATMR1_CAPT_0,
    SV_GPIO_AF_ATMR1_CAPT_1,
    SV_GPIO_AF_ATMR1_CAPT_2,
    SV_GPIO_AF_ATMR1_CAPT_3,
    SV_GPIO_AF_ATMR1_CAPT_4,
    
    /* ATMR2 定时器功能 */
    SV_GPIO_AF_ATMR2_COMP_0,
    SV_GPIO_AF_ATMR2_COMP_1,
    SV_GPIO_AF_ATMR2_COMP_2,
    SV_GPIO_AF_ATMR2_COMP_3,
    SV_GPIO_AF_ATMR2_COMP_4,
    SV_GPIO_AF_ATMR2_CAPT_0,
    SV_GPIO_AF_ATMR2_CAPT_1,
    SV_GPIO_AF_ATMR2_CAPT_2,
    SV_GPIO_AF_ATMR2_CAPT_3,
    SV_GPIO_AF_ATMR2_CAPT_4,
    
    /* UART0 功能 */
    SV_GPIO_AF_UART0_TXD,
    SV_GPIO_AF_UART0_RXD,
    SV_GPIO_AF_UART0_DE,
    SV_GPIO_AF_UART0_RTS,
    SV_GPIO_AF_UART0_CTS,
    
    /* UART1 功能 */
    SV_GPIO_AF_UART1_TXD,
    SV_GPIO_AF_UART1_RXD,
    SV_GPIO_AF_UART1_DE,
    SV_GPIO_AF_UART1_RTS,
    SV_GPIO_AF_UART1_CTS,
    
    /* UART2 功能 */
    SV_GPIO_AF_UART2_TXD,
    SV_GPIO_AF_UART2_RXD,
    SV_GPIO_AF_UART2_DE,
    SV_GPIO_AF_UART2_RTS,
    SV_GPIO_AF_UART2_CTS,
    
    /* UART3 功能 */
    SV_GPIO_AF_UART3_TXD,
    SV_GPIO_AF_UART3_RXD,
    SV_GPIO_AF_UART3_DE,
    SV_GPIO_AF_UART3_RTS,
    SV_GPIO_AF_UART3_CTS,
    
    /* UART4 功能 */
    SV_GPIO_AF_UART4_TXD,
    SV_GPIO_AF_UART4_RXD,
    SV_GPIO_AF_UART4_DE,
    SV_GPIO_AF_UART4_RTS,
    SV_GPIO_AF_UART4_CTS,
    
    /* UART5 功能 */
    SV_GPIO_AF_UART5_TXD,
    SV_GPIO_AF_UART5_RXD,
    SV_GPIO_AF_UART5_DE,
    SV_GPIO_AF_UART5_RTS,
    SV_GPIO_AF_UART5_CTS,
    
    /* UART6 功能 */
    SV_GPIO_AF_UART6_TXD,
    SV_GPIO_AF_UART6_RXD,
    SV_GPIO_AF_UART6_DE,
    SV_GPIO_AF_UART6_RTS,
    SV_GPIO_AF_UART6_CTS,
    
    /* UART7 功能 */
    SV_GPIO_AF_UART7_TXD,
    SV_GPIO_AF_UART7_RXD,
    SV_GPIO_AF_UART7_DE,
    SV_GPIO_AF_UART7_RTS,
    SV_GPIO_AF_UART7_CTS,
    
    /* I2C0 功能 */
    SV_GPIO_AF_I2C0_SCL,
    SV_GPIO_AF_I2C0_SDA,
    
    /* I2C1 功能 */
    SV_GPIO_AF_I2C1_SCL,
    SV_GPIO_AF_I2C1_SDA,
    
    /* I2C2 功能 */
    SV_GPIO_AF_I2C2_SCL,
    SV_GPIO_AF_I2C2_SDA,
    
    /* I2C3 功能 */
    SV_GPIO_AF_I2C3_SCL,
    SV_GPIO_AF_I2C3_SDA,
    
    /* SPI0 功能 */
    SV_GPIO_AF_SPI0_SCLK,
    SV_GPIO_AF_SPI0_MISO,
    SV_GPIO_AF_SPI0_MOSI,
    SV_GPIO_AF_SPI0_DAT2,
    SV_GPIO_AF_SPI0_DAT3,
    SV_GPIO_AF_SPI0_CS_0,
    SV_GPIO_AF_SPI0_CS_1,
    SV_GPIO_AF_SPI0_CS_2,
    SV_GPIO_AF_SPI0_CS_3,
    SV_GPIO_AF_SPI0_DIO,
    
    /* SPI1 功能 */
    SV_GPIO_AF_SPI1_SCLK,
    SV_GPIO_AF_SPI1_MISO,
    SV_GPIO_AF_SPI1_MOSI,
    SV_GPIO_AF_SPI1_DAT2,
    SV_GPIO_AF_SPI1_DAT3,
    SV_GPIO_AF_SPI1_CS_0,
    SV_GPIO_AF_SPI1_CS_1,
    SV_GPIO_AF_SPI1_CS_2,
    SV_GPIO_AF_SPI1_CS_3,
    SV_GPIO_AF_SPI1_DIO,
    
    /* SPI2 功能 */
    SV_GPIO_AF_SPI2_SCLK,
    SV_GPIO_AF_SPI2_MISO,
    SV_GPIO_AF_SPI2_MOSI,
    SV_GPIO_AF_SPI2_DAT2,
    SV_GPIO_AF_SPI2_DAT3,
    SV_GPIO_AF_SPI2_CS_0,
    SV_GPIO_AF_SPI2_CS_1,
    SV_GPIO_AF_SPI2_CS_2,
    SV_GPIO_AF_SPI2_CS_3,
    SV_GPIO_AF_SPI2_DIO,
    
    /* SPI3 功能 */
    SV_GPIO_AF_SPI3_SCLK,
    SV_GPIO_AF_SPI3_MISO,
    SV_GPIO_AF_SPI3_MOSI,
    SV_GPIO_AF_SPI3_DAT2,
    SV_GPIO_AF_SPI3_DAT3,
    SV_GPIO_AF_SPI3_CS_0,
    SV_GPIO_AF_SPI3_CS_1,
    SV_GPIO_AF_SPI3_CS_2,
    SV_GPIO_AF_SPI3_CS_3,
    SV_GPIO_AF_SPI3_DIO,
    
    /* MCAN0 功能 */
    SV_GPIO_AF_MCAN0_TXD,
    SV_GPIO_AF_MCAN0_RXD,
    SV_GPIO_AF_MCAN0_STBY,
    
    /* MCAN1 功能 */
    SV_GPIO_AF_MCAN1_TXD,
    SV_GPIO_AF_MCAN1_RXD,
    SV_GPIO_AF_MCAN1_STBY,
    
    /* MCAN2 功能 */
    SV_GPIO_AF_MCAN2_TXD,
    SV_GPIO_AF_MCAN2_RXD,
    SV_GPIO_AF_MCAN2_STBY,
    
    /* MCAN3 功能 */
    SV_GPIO_AF_MCAN3_TXD,
    SV_GPIO_AF_MCAN3_RXD,
    SV_GPIO_AF_MCAN3_STBY,
    
    /* MCAN4 功能 */
    SV_GPIO_AF_MCAN4_TXD,
    SV_GPIO_AF_MCAN4_RXD,
    SV_GPIO_AF_MCAN4_STBY,
    
    /* MCAN5 功能 */
    SV_GPIO_AF_MCAN5_TXD,
    SV_GPIO_AF_MCAN5_RXD,
    SV_GPIO_AF_MCAN5_STBY,
    
    /* MCAN6 功能 */
    SV_GPIO_AF_MCAN6_TXD,
    SV_GPIO_AF_MCAN6_RXD,
    SV_GPIO_AF_MCAN6_STBY,
    
    /* MCAN7 功能 */
    SV_GPIO_AF_MCAN7_TXD,
    SV_GPIO_AF_MCAN7_RXD,
    SV_GPIO_AF_MCAN7_STBY,
    
    /* PDM0 功能 */
    SV_GPIO_AF_PDM0_CLK,
    SV_GPIO_AF_PDM0_D_0,
    SV_GPIO_AF_PDM0_D_1,
    SV_GPIO_AF_PDM0_D_2,
    SV_GPIO_AF_PDM0_D_3,
    
    /* I2S0 功能 */
    SV_GPIO_AF_I2S0_MCLK,
    SV_GPIO_AF_I2S0_BCLK,
    SV_GPIO_AF_I2S0_FCLK,
    SV_GPIO_AF_I2S0_TXD_0,
    SV_GPIO_AF_I2S0_TXD_1,
    SV_GPIO_AF_I2S0_TXD_2,
    SV_GPIO_AF_I2S0_TXD_3,
    SV_GPIO_AF_I2S0_RXD_0,
    SV_GPIO_AF_I2S0_RXD_1,
    SV_GPIO_AF_I2S0_RXD_2,
    SV_GPIO_AF_I2S0_RXD_3,
    
    /* I2S1 功能 */
    SV_GPIO_AF_I2S1_MCLK,
    SV_GPIO_AF_I2S1_BCLK,
    SV_GPIO_AF_I2S1_FCLK,
    SV_GPIO_AF_I2S1_TXD_0,
    SV_GPIO_AF_I2S1_TXD_1,
    SV_GPIO_AF_I2S1_TXD_2,
    SV_GPIO_AF_I2S1_TXD_3,
    SV_GPIO_AF_I2S1_RXD_0,
    SV_GPIO_AF_I2S1_RXD_1,
    SV_GPIO_AF_I2S1_RXD_2,
    SV_GPIO_AF_I2S1_RXD_3,
    
    /* I2S2 功能 */
    SV_GPIO_AF_I2S2_MCLK,
    SV_GPIO_AF_I2S2_BCLK,
    SV_GPIO_AF_I2S2_FCLK,
    SV_GPIO_AF_I2S2_TXD_0,
    SV_GPIO_AF_I2S2_TXD_1,
    SV_GPIO_AF_I2S2_TXD_2,
    SV_GPIO_AF_I2S2_TXD_3,
    SV_GPIO_AF_I2S2_RXD_0,
    SV_GPIO_AF_I2S2_RXD_1,
    SV_GPIO_AF_I2S2_RXD_2,
    SV_GPIO_AF_I2S2_RXD_3,
    
    /* I2S3 功能 */
    SV_GPIO_AF_I2S3_MCLK,
    SV_GPIO_AF_I2S3_BCLK,
    SV_GPIO_AF_I2S3_FCLK,
    SV_GPIO_AF_I2S3_TXD_0,
    SV_GPIO_AF_I2S3_TXD_1,
    SV_GPIO_AF_I2S3_TXD_2,
    SV_GPIO_AF_I2S3_TXD_3,
    SV_GPIO_AF_I2S3_RXD_0,
    SV_GPIO_AF_I2S3_RXD_1,
    SV_GPIO_AF_I2S3_RXD_2,
    SV_GPIO_AF_I2S3_RXD_3,
    
    /* DAO 功能 */
    SV_GPIO_AF_DAO_RN,
    SV_GPIO_AF_DAO_RP,
    SV_GPIO_AF_DAO_LN,
    SV_GPIO_AF_DAO_LP,
    
    /* rgb 显示功能 */
    SV_GPIO_AF_RGB0_CLK,
    SV_GPIO_AF_RGB0_EN,
    SV_GPIO_AF_RGB0_HSYNC,
    SV_GPIO_AF_RGB0_VSYNC,
    SV_GPIO_AF_RGB0_R_0,
    SV_GPIO_AF_RGB0_R_1,
    SV_GPIO_AF_RGB0_R_2,
    SV_GPIO_AF_RGB0_R_3,
    SV_GPIO_AF_RGB0_R_4,
    SV_GPIO_AF_RGB0_R_5,
    SV_GPIO_AF_RGB0_R_6,
    SV_GPIO_AF_RGB0_R_7,
    SV_GPIO_AF_RGB0_G_0,
    SV_GPIO_AF_RGB0_G_1,
    SV_GPIO_AF_RGB0_G_2,
    SV_GPIO_AF_RGB0_G_3,
    SV_GPIO_AF_RGB0_G_4,
    SV_GPIO_AF_RGB0_G_5,
    SV_GPIO_AF_RGB0_G_6,
    SV_GPIO_AF_RGB0_G_7,
    SV_GPIO_AF_RGB0_B_0,
    SV_GPIO_AF_RGB0_B_1,
    SV_GPIO_AF_RGB0_B_2,
    SV_GPIO_AF_RGB0_B_3,
    SV_GPIO_AF_RGB0_B_4,
    SV_GPIO_AF_RGB0_B_5,
    SV_GPIO_AF_RGB0_B_6,
    SV_GPIO_AF_RGB0_B_7,
    
    /* CAM0 摄像头功能 */
    SV_GPIO_AF_CAM0_XCLK,
    SV_GPIO_AF_CAM0_PIXCLK,
    SV_GPIO_AF_CAM0_HSYNC,
    SV_GPIO_AF_CAM0_VSYNC,
    SV_GPIO_AF_CAM0_D_2,
    SV_GPIO_AF_CAM0_D_3,
    SV_GPIO_AF_CAM0_D_4,
    SV_GPIO_AF_CAM0_D_5,
    SV_GPIO_AF_CAM0_D_6,
    SV_GPIO_AF_CAM0_D_7,
    SV_GPIO_AF_CAM0_D_8,
    SV_GPIO_AF_CAM0_D_9,
    
    /* SDC0 SD卡功能 */
    SV_GPIO_AF_SDC0_RSTN,
    SV_GPIO_AF_SDC0_CMD,
    SV_GPIO_AF_SDC0_CLK,
    SV_GPIO_AF_SDC0_DS,
    SV_GPIO_AF_SDC0_DATA_0,
    SV_GPIO_AF_SDC0_DATA_1,
    SV_GPIO_AF_SDC0_DATA_2,
    SV_GPIO_AF_SDC0_DATA_3,
    SV_GPIO_AF_SDC0_DATA_4,
    SV_GPIO_AF_SDC0_DATA_5,
    SV_GPIO_AF_SDC0_DATA_6,
    SV_GPIO_AF_SDC0_DATA_7,
    
    /* SDC1 SD卡功能 */
    SV_GPIO_AF_SDC1_VON,
    SV_GPIO_AF_SDC1_VSEL,
    SV_GPIO_AF_SDC1_CDN,
    SV_GPIO_AF_SDC1_WP,
    SV_GPIO_AF_SDC1_CLK,
    SV_GPIO_AF_SDC1_CMD,
    SV_GPIO_AF_SDC1_RSTN,
    SV_GPIO_AF_SDC1_DS,
    SV_GPIO_AF_SDC1_DATA_0,
    SV_GPIO_AF_SDC1_DATA_1,
    SV_GPIO_AF_SDC1_DATA_2,
    SV_GPIO_AF_SDC1_DATA_3,
    SV_GPIO_AF_SDC1_DATA_4,
    SV_GPIO_AF_SDC1_DATA_5,
    SV_GPIO_AF_SDC1_DATA_6,
    SV_GPIO_AF_SDC1_DATA_7,
    
    /* JTAG 功能 */
    SV_GPIO_AF_JTAG_TDO,
    SV_GPIO_AF_JTAG_TDI,
    SV_GPIO_AF_JTAG_TCK,
    SV_GPIO_AF_JTAG_TMS,
    SV_GPIO_AF_JTAG_TRST,
    
    /* 以太网 ETH0 功能 */
    SV_GPIO_AF_ETH0_TXD_0,
    SV_GPIO_AF_ETH0_TXD_1,
    SV_GPIO_AF_ETH0_TXD_2,
    SV_GPIO_AF_ETH0_TXD_3,
    SV_GPIO_AF_ETH0_TXCK,
    SV_GPIO_AF_ETH0_TXEN,
    SV_GPIO_AF_ETH0_RXD_0,
    SV_GPIO_AF_ETH0_RXD_1,
    SV_GPIO_AF_ETH0_RXD_2,
    SV_GPIO_AF_ETH0_RXD_3,
    SV_GPIO_AF_ETH0_RXCK,
    SV_GPIO_AF_ETH0_RXDV,
    SV_GPIO_AF_ETH0_MDC,
    SV_GPIO_AF_ETH0_MDIO,
    SV_GPIO_AF_ETH0_EVTI_0,
    SV_GPIO_AF_ETH0_EVTI_1,
    SV_GPIO_AF_ETH0_EVTI_2,
    SV_GPIO_AF_ETH0_EVTI_3,
    SV_GPIO_AF_ETH0_EVTO_0,
    SV_GPIO_AF_ETH0_EVTO_1,
    SV_GPIO_AF_ETH0_EVTO_2,
    SV_GPIO_AF_ETH0_EVTO_3,
    
    /* XPI 外设接口功能 */
    SV_GPIO_AF_XPI_SLV_DQS,
    SV_GPIO_AF_XPI_SLV_CLK,
    SV_GPIO_AF_XPI_SLV_CSN,
    SV_GPIO_AF_XPI_SLV_ADQ_0,
    SV_GPIO_AF_XPI_SLV_ADQ_1,
    SV_GPIO_AF_XPI_SLV_ADQ_2,
    SV_GPIO_AF_XPI_SLV_ADQ_3,
    SV_GPIO_AF_XPI_SLV_ERR,
    SV_GPIO_AF_XPI_SLV_RDY,
    
    /* XPI0_CA 功能 */
    SV_GPIO_AF_XPI0_CA_CS0,
    SV_GPIO_AF_XPI0_CA_CS1,
    SV_GPIO_AF_XPI0_CA_SCLK,
    SV_GPIO_AF_XPI0_CA_DQS,
    SV_GPIO_AF_XPI0_CA_D_0,
    SV_GPIO_AF_XPI0_CA_D_1,
    SV_GPIO_AF_XPI0_CA_D_2,
    SV_GPIO_AF_XPI0_CA_D_3,
    
    /* XPI0_CB 功能 */
    SV_GPIO_AF_XPI0_CB_CS0,
    SV_GPIO_AF_XPI0_CB_CS1,
    SV_GPIO_AF_XPI0_CB_SCLK,
    SV_GPIO_AF_XPI0_CB_DQS,
    SV_GPIO_AF_XPI0_CB_D_0,
    SV_GPIO_AF_XPI0_CB_D_1,
    SV_GPIO_AF_XPI0_CB_D_2,
    SV_GPIO_AF_XPI0_CB_D_3,
    
    /* 系统控制功能 */
    SV_GPIO_AF_SYSCTL_CLK_OBS_0,
    SV_GPIO_AF_SYSCTL_CLK_OBS_1,
    SV_GPIO_AF_SYSCTL_CLK_OBS_2,
    SV_GPIO_AF_SYSCTL_CLK_OBS_3,
    
    /* ADC 功能 */
    SV_GPIO_AF_ADC0_DBG,
    
    /* USB0 功能 */
    SV_GPIO_AF_USB0_PWR,
    SV_GPIO_AF_USB0_ID,
    SV_GPIO_AF_USB0_OC,
    
    /* SOC 参考功能 */
    SV_GPIO_AF_SOC_REF0,
    SV_GPIO_AF_SOC_REF1,
    
    /* CPU 功能 */
    SV_GPIO_AF_CPU0_NMI,
    
    /* 结束标志 */
    SV_GPIO_AF_MAX
} sv_gpio_alternate_func_t;

/* 引脚功能配置项 */
typedef struct {
    sv_gpio_alternate_func_t func;      /* 功能类型 */
    sv_uint16_t alt_num;                 /* ALT编号 */
} sv_gpio_alternate_func_item_t;

/**
 * @brief GPIO引脚模式(统一定义)
 */
typedef enum {
    SV_GPIO_MODE_INPUT = 0,       /* 输入模式 */
    SV_GPIO_MODE_OUTPUT,          /* 输出模式 */
    SV_GPIO_MODE_ALTERNATE,       /* 复用功能模式 */
    SV_GPIO_MODE_ANALOG           /* 模拟模式 */
} sv_gpio_mode_t;

/**
 * @brief GPIO上拉/下拉配置(统一定义)
 */
typedef enum {
    
    SV_GPIO_PULL_DOWN = 0,  /* 下拉 */
    SV_GPIO_PULL_UP,        /* 上拉 */
    SV_GPIO_PULL_NONE       /* 无上下拉 */
} sv_gpio_pull_t;

/**
 * @brief GPIO输出模式：推挽/开漏配置(统一定义)
 */
typedef enum {
    SV_GPIO_OUT_TYPE_PP,           /* 推挽输出 */
    SV_GPIO_OUT_TYPE_OD            /* 开漏输出 */
} sv_gpio_out_type_t;

/* 注: GPIO引脚配置结构体(统一定义)属HAL层类型 sv_hal_gpio_config_t, 定义见 hal_common_gpio.h */

/* 注: IO 输入/输出跨层共享类型已拆分至独立公共头文件, 本文件不再定义:
 *   - IO输入: sv_io_in_cfg_t / sv_io_in_err_t / sv_io_in_active_t → common_io_in.h
 *   - IO输出: sv_io_out_cfg_t                                     → common_io_out.h
 */

#ifdef __cplusplus
}
#endif

#endif /* COMMON_GPIO_H */
