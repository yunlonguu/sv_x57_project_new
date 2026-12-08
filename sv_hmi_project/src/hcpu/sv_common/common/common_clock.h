/**
 * @file common_clock.h
 * @brief 时钟 通用层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 * @note 本文件只定义与芯片无关的公共类型(错误码 / 频率 / 时钟源 / 逻辑外设号);
 *       具体芯片的时钟模块编号由 HAL 层内部映射表完成转换,
 *       上层仅依赖本头文件, 不感知芯片差异
 */

#ifndef COMMON_CLOCK_H
#define COMMON_CLOCK_H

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
#define EXTERN_SV_COMMON_CLOCK extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief 时钟模块错误码 (范围: -100 ~ -199)
 */
typedef enum {
    SV_CLOCK_OK                     = 1,        /* 操作成功                      */
    SV_CLOCK_ERROR                  = -100,     /* 通用错误                      */
    SV_CLOCK_ERROR_PARAM            = -101,     /* 参数错误 (外设号/指针无效)     */
    SV_CLOCK_ERROR_NOT_INIT         = -102,     /* 模块未初始化                  */
    SV_CLOCK_ERROR_NO_MODULE        = -103,     /* 该外设无时钟模块 (无门控可操作) */
    SV_CLOCK_ERROR_NOT_SUPPORTED    = -104,     /* 该外设不支持此操作             */
    SV_CLOCK_ERROR_HARDWARE         = -105      /* 硬件/底层驱动操作失败          */
} sv_clock_err_t;

/** @brief 时钟频率类型 (单位: Hz) */
typedef sv_uint32_t sv_clock_freq_t;

/**
 * @brief 时钟源类型枚举 (跨层共享)
 * @note  具体可选值随芯片/外设而定; 外设不支持时返回 SV_CLOCK_ERROR_NOT_SUPPORTED
 */
typedef enum {
    SV_CLOCK_SOURCE_DEFAULT = 0,    /* 默认时钟源 (保持现状)         */
    SV_CLOCK_SOURCE_HFXTAL,         /* 外部高速晶振                  */
    SV_CLOCK_SOURCE_HFCLK,          /* 内部高速 RC 时钟              */
    SV_CLOCK_SOURCE_LFXTAL,         /* 外部低速晶振                  */
    SV_CLOCK_SOURCE_LFCLK,          /* 内部低速 RC 时钟              */
    SV_CLOCK_SOURCE_PLL1,           /* 锁相环 1                      */
    SV_CLOCK_SOURCE_PLL2,           /* 锁相环 2                      */
    SV_CLOCK_SOURCE_MAX
} sv_clock_source_t;

/**
 * @brief 外设时钟模块枚举 (逻辑外设号)
 * @note  本枚举为逻辑抽象, 取值与底层驱动的时钟模块编号无依赖关系, HAL 内部经映射表转换;
 *        SV_CLOCK_PERIPH_NONE 仅作无效边界, 不可作为参数传入
 * @note  芯片上无独立时钟门控的外设 (如 RTC) 保留占位,
 *        调用 enable 时返回 SV_CLOCK_ERROR_NO_MODULE
 */
typedef enum {
    SV_CLOCK_PERIPH_NONE = 0,       /* 无效占位 (仅作边界, 不可作为入参) */

    /* ---------- 系统与内核 ---------- */
    SV_CLOCK_PERIPH_DMAC1,          /* DMA 控制器 1                  */
    SV_CLOCK_PERIPH_DMAC2,          /* DMA 控制器 2                  */
    SV_CLOCK_PERIPH_DMAC3,          /* DMA 控制器 3                  */
    SV_CLOCK_PERIPH_EXTDMA,         /* 扩展 DMA                      */
    SV_CLOCK_PERIPH_MAILBOX1,       /* 处理器间邮箱 1                */
    SV_CLOCK_PERIPH_MAILBOX2,       /* 处理器间邮箱 2                */
    SV_CLOCK_PERIPH_SYSCFG1,        /* 系统配置 1                    */
    SV_CLOCK_PERIPH_SYSCFG2,        /* 系统配置 2                    */
    SV_CLOCK_PERIPH_PATCH,          /* 补丁控制器                    */
    SV_CLOCK_PERIPH_EPIC,           /* 中断控制器                    */
    SV_CLOCK_PERIPH_ACPU,           /* 应用核 ACPU                   */
    SV_CLOCK_PERIPH_BUSMON1,        /* 总线监控 1                    */
    SV_CLOCK_PERIPH_BUSMON2,        /* 总线监控 2                    */
    SV_CLOCK_PERIPH_BUSMON3,        /* 总线监控 3                    */
    SV_CLOCK_PERIPH_PTC1,           /* PTC 控制器 1                  */
    SV_CLOCK_PERIPH_PTC2,           /* PTC 控制器 2                  */

    /* ---------- 引脚与 GPIO ---------- */
    SV_CLOCK_PERIPH_PINMUX1,        /* 引脚复用控制器 1              */
    SV_CLOCK_PERIPH_PINMUX2,        /* 引脚复用控制器 2              */
    SV_CLOCK_PERIPH_GPIO1,          /* GPIO 组 1 (GPIOA)             */
    SV_CLOCK_PERIPH_GPIO2,          /* GPIO 组 2 (GPIOB)             */

    /* ---------- 串口与总线 ---------- */
    SV_CLOCK_PERIPH_USART1,         /* 串口 1                        */
    SV_CLOCK_PERIPH_USART2,         /* 串口 2                        */
    SV_CLOCK_PERIPH_USART3,         /* 串口 3                        */
    SV_CLOCK_PERIPH_USART4,         /* 串口 4                        */
    SV_CLOCK_PERIPH_USART5,         /* 串口 5                        */
    SV_CLOCK_PERIPH_USART6,         /* 串口 6                        */
    SV_CLOCK_PERIPH_SPI1,           /* SPI 1                         */
    SV_CLOCK_PERIPH_SPI2,           /* SPI 2                         */
    SV_CLOCK_PERIPH_SPI3,           /* SPI 3                         */
    SV_CLOCK_PERIPH_SPI4,           /* SPI 4                         */
    SV_CLOCK_PERIPH_I2C1,           /* I2C 1                         */
    SV_CLOCK_PERIPH_I2C2,           /* I2C 2                         */
    SV_CLOCK_PERIPH_I2C3,           /* I2C 3                         */
    SV_CLOCK_PERIPH_I2C4,           /* I2C 4                         */
    SV_CLOCK_PERIPH_I2C5,           /* I2C 5                         */
    SV_CLOCK_PERIPH_I2C6,           /* I2C 6                         */
    SV_CLOCK_PERIPH_I2C7,           /* I2C 7                         */
    SV_CLOCK_PERIPH_CAN1,           /* CAN 1                         */
    SV_CLOCK_PERIPH_CAN2,           /* CAN 2                         */
    SV_CLOCK_PERIPH_USBC,           /* USB 控制器                    */

    /* ---------- 定时器 ---------- */
    SV_CLOCK_PERIPH_GPTIM1,         /* 通用定时器 1                  */
    SV_CLOCK_PERIPH_GPTIM2,         /* 通用定时器 2                  */
    SV_CLOCK_PERIPH_GPTIM3,         /* 通用定时器 3                  */
    SV_CLOCK_PERIPH_GPTIM4,         /* 通用定时器 4                  */
    SV_CLOCK_PERIPH_GPTIM5,         /* 通用定时器 5                  */
    SV_CLOCK_PERIPH_ATIM1,          /* 高级定时器 1                  */
    SV_CLOCK_PERIPH_ATIM2,          /* 高级定时器 2                  */
    SV_CLOCK_PERIPH_BTIM1,          /* 基本定时器 1                  */
    SV_CLOCK_PERIPH_BTIM2,          /* 基本定时器 2                  */
    SV_CLOCK_PERIPH_BTIM3,          /* 基本定时器 3                  */
    SV_CLOCK_PERIPH_BTIM4,          /* 基本定时器 4                  */

    /* ---------- 模拟 ---------- */
    SV_CLOCK_PERIPH_GPADC,          /* 通用 ADC                      */
    SV_CLOCK_PERIPH_SDADC,          /* Sigma-Delta ADC               */
    SV_CLOCK_PERIPH_TSEN,           /* 温度传感器                    */
    SV_CLOCK_PERIPH_LPCOMP,         /* 低功耗比较器                  */

    /* ---------- 显示与图像 ---------- */
    SV_CLOCK_PERIPH_LCDC1,          /* LCD 控制器 1                  */
    SV_CLOCK_PERIPH_LCDC2,          /* LCD 控制器 2                  */
    SV_CLOCK_PERIPH_DSI,            /* MIPI DSI                      */
    SV_CLOCK_PERIPH_DSIPHY,         /* MIPI DSI PHY                  */
    SV_CLOCK_PERIPH_DSIHOST,        /* MIPI DSI Host                 */
    SV_CLOCK_PERIPH_GPU,            /* 图形处理器                    */
    SV_CLOCK_PERIPH_JPEGD,          /* JPEG 解码器                   */
    SV_CLOCK_PERIPH_JDEC,           /* JPEG 解码                     */
    SV_CLOCK_PERIPH_JENC,           /* JPEG 编码                     */
    SV_CLOCK_PERIPH_DCMI,           /* 摄像头接口                    */

    /* ---------- 存储与外设接口 ---------- */
    SV_CLOCK_PERIPH_SDMMC1,         /* SD/MMC 控制器 1 (含 SDIO)     */
    SV_CLOCK_PERIPH_SDMMC2,         /* SD/MMC 控制器 2 (含 SDIO)     */
    SV_CLOCK_PERIPH_MPI1,           /* 存储/外设接口 MPI1            */
    SV_CLOCK_PERIPH_MPI2,           /* 存储/外设接口 MPI2            */
    SV_CLOCK_PERIPH_MPI3,           /* 存储/外设接口 MPI3            */
    SV_CLOCK_PERIPH_MPI4,           /* 存储/外设接口 MPI4            */
    SV_CLOCK_PERIPH_MPI5,           /* 存储/外设接口 MPI5            */
    SV_CLOCK_PERIPH_EFUSEC,         /* 电子熔丝控制器                */

    /* ---------- 音频 ---------- */
    SV_CLOCK_PERIPH_I2S1,           /* I2S 1                         */
    SV_CLOCK_PERIPH_I2S2,           /* I2S 2                         */
    SV_CLOCK_PERIPH_I2S3,           /* I2S 3                         */
    SV_CLOCK_PERIPH_PDM1,           /* PDM 1                         */
    SV_CLOCK_PERIPH_PDM2,           /* PDM 2                         */
    SV_CLOCK_PERIPH_AUDCODEC,       /* 音频编解码器                  */
    SV_CLOCK_PERIPH_AUDCODEC_HP,    /* 音频编解码器 (HP)             */
    SV_CLOCK_PERIPH_AUDCODEC_LP,    /* 音频编解码器 (LP)             */
    SV_CLOCK_PERIPH_AUDPRC,         /* 音频处理单元                  */

    /* ---------- 无线 ---------- */
    SV_CLOCK_PERIPH_MAC,            /* 无线 MAC                      */
    SV_CLOCK_PERIPH_PHY,            /* 无线 PHY                      */
    SV_CLOCK_PERIPH_RFC,            /* 射频控制器                    */

    /* ---------- 安全与算法加速 ---------- */
    SV_CLOCK_PERIPH_AES,            /* AES 加解密                    */
    SV_CLOCK_PERIPH_CRC1,           /* CRC 校验 1                    */
    SV_CLOCK_PERIPH_CRC2,           /* CRC 校验 2                    */
    SV_CLOCK_PERIPH_TRNG,           /* 真随机数发生器                */
    SV_CLOCK_PERIPH_SECU1,          /* 安全引擎 1                    */
    SV_CLOCK_PERIPH_SECU2,          /* 安全引擎 2                    */
    SV_CLOCK_PERIPH_SCI,            /* 安全接口                      */
    SV_CLOCK_PERIPH_EZIP,           /* 解压引擎                      */
    SV_CLOCK_PERIPH_FFT1,           /* FFT 加速 1                    */
    SV_CLOCK_PERIPH_FFT2,           /* FFT 加速 2                    */
    SV_CLOCK_PERIPH_FACC1,          /* 浮点加速 1                    */
    SV_CLOCK_PERIPH_FACC2,          /* 浮点加速 2                    */
    SV_CLOCK_PERIPH_NNACC1,         /* 神经网络加速 1                */
    SV_CLOCK_PERIPH_NNACC2,         /* 神经网络加速 2                */

    /* ---------- 无独立时钟门控 (保留占位) ---------- */
    SV_CLOCK_PERIPH_RTC,            /* RTC (无独立时钟门控)          */

    SV_CLOCK_PERIPH_MAX             /* 枚举上限 (仅作边界, 不可作为入参) */
} sv_clock_periph_t;

#ifdef __cplusplus
}
#endif

#endif /* COMMON_CLOCK_H */
