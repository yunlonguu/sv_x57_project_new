/**
 * @file hal_common_spi.h
 * @brief SPI HAL层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 */

#ifndef HAL_COMMON_SPI_H
#define HAL_COMMON_SPI_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_spi.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_HAL_COMMON_SPI extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief HAL层SPI通道枚举
 * @note  通道号与芯片SPI硬件编号一一对应: 通道N → SPI N → RT-Thread总线 "spiN"
 * @note  SF32LB58X 仅有 SPI1 ~ SPI4 (无 SPI0 硬件), 故 SV_HAL_SPI_CHANNEL_0
 *        无对应设备, 初始化会返回 SV_SPI_ERROR_NO_DEVICE
 * @note  RT-Thread SPI 为"总线+设备"模型, HAL内部会为每个通道挂载一个虚拟设备
 */
typedef enum {
    SV_HAL_SPI_CHANNEL_0 = 0,
    SV_HAL_SPI_CHANNEL_1 = 1,
    SV_HAL_SPI_CHANNEL_2 = 2,
    SV_HAL_SPI_CHANNEL_3 = 3,
    SV_HAL_SPI_CHANNEL_4 = 4,
    SV_HAL_SPI_CHANNEL_MAX
} sv_hal_spi_channel_t;

/**
 * @brief HAL层SPI配置结构体
 */
typedef struct {
    sv_hal_spi_channel_t    physical_channel;   /* SPI物理通道号          */
    sv_spi_mode_t           mode;               /* 工作模式 (CPOL/CPHA)   */
    sv_spi_bit_order_t      bit_order;          /* 位序 (MSB/LSB)         */
    sv_spi_role_t           role;               /* 主从角色               */
    sv_uint32_t             max_hz;             /* 最大时钟频率(Hz)       */
    sv_uint8_t              data_width;         /* 数据宽度(bit), 4~32    */
} sv_hal_spi_config_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* HAL_COMMON_SPI_H */
