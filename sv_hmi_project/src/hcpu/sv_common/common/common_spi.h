/**
 * @file common_spi.h
 * @brief SPI 通用层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 * @note 本文件只定义与芯片无关的 SPI 公共类型(工作模式 / 位序 / 双工 / 角色 / 错误码),
 *       各层 (HAL/BSP/Server) 统一复用
 */

#ifndef COMMON_SPI_H
#define COMMON_SPI_H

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
#define EXTERN_SV_COMMON_SPI extern

/* SPI默认配置 */
#define SV_SPI_DEFAULT_MAX_HZ       10000000U   /* 默认时钟频率: 10MHz */
#define SV_SPI_DEFAULT_DATA_WIDTH   8U          /* 默认数据宽度: 8bit  */
#define SV_SPI_DEFAULT_MODE         SV_SPI_MODE_0
#define SV_SPI_DEFAULT_BIT_ORDER    SV_SPI_MSB_FIRST

/* SPI数据宽度上下限 (受 RT-Thread SPI 框架约束) */
#define SV_SPI_DATA_WIDTH_MIN       4U
#define SV_SPI_DATA_WIDTH_MAX       32U

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief SPI工作模式枚举 (CPOL/CPHA 组合)
 * @note CPOL: 时钟极性(空闲电平), CPHA: 时钟相位(采样边沿)
 */
typedef enum {
    SV_SPI_MODE_0 = 0,      /* CPOL=0, CPHA=0 (空闲低电平, 第1边沿采样) */
    SV_SPI_MODE_1 = 1,      /* CPOL=0, CPHA=1 (空闲低电平, 第2边沿采样) */
    SV_SPI_MODE_2 = 2,      /* CPOL=1, CPHA=0 (空闲高电平, 第1边沿采样) */
    SV_SPI_MODE_3 = 3       /* CPOL=1, CPHA=1 (空闲高电平, 第2边沿采样) */
} sv_spi_mode_t;

/**
 * @brief SPI数据传输位序枚举
 */
typedef enum {
    SV_SPI_MSB_FIRST = 0,   /* 高位在前 */
    SV_SPI_LSB_FIRST = 1    /* 低位在前 */
} sv_spi_bit_order_t;

/**
 * @brief SPI双工模式枚举 (决定硬件信号线数量与接线方式)
 * @note 全双工: 4线 —— CLK / DO(MOSI) / DI(MISO) / CS
 *       收发用各自独立的数据线, 可同时进行
 * @note 半双工: 3线 —— CLK / DIO / CS
 *       SI 与 SO 共用一根双向数据线, 同一时刻只能发或收
 * @warning 半双工与全双工的管脚复用档位不同:
 *          同一 PAD 上 DO 与 DIO 是 pinmux 的不同 select (如 PB16: SPI4_DO=1, SPI4_DIO=4),
 *          并非两个独立管脚, 切换双工模式需同步修改板级 bsp_pinmux.c 的管脚配置
 */
typedef enum {
    SV_SPI_DUPLEX_FULL = 0,   /* 全双工 (4线: CLK/DO/DI/CS) */
    SV_SPI_DUPLEX_HALF = 1    /* 半双工 (3线: CLK/DIO/CS, SI/SO 共用) */
} sv_spi_duplex_t;

/**
 * @brief SPI主从角色枚举
 * @note 当前平台仅支持主机模式, 从机模式预留
 */
typedef enum {
    SV_SPI_ROLE_MASTER = 0, /* 主机模式 */
    SV_SPI_ROLE_SLAVE  = 1  /* 从机模式 (预留, 暂不支持) */
} sv_spi_role_t;

/**
 * @brief SPI错误码枚举
 * @note 错误码范围: -100 ~ -199 (SPI模块专用)
 */
typedef enum {
    SV_SPI_OK                = 0,      /* 操作成功            */
    SV_SPI_ERROR             = -100,   /* 通用错误            */
    SV_SPI_ERROR_TIMEOUT     = -101,   /* 超时错误            */
    SV_SPI_ERROR_PARAM       = -102,   /* 参数错误            */
    SV_SPI_ERROR_BUSY        = -103,   /* 总线忙              */
    SV_SPI_ERROR_NOT_INIT    = -104,   /* 未初始化            */
    SV_SPI_ERROR_NO_DEVICE   = -105,   /* 设备/总线不存在     */
    SV_SPI_ERROR_NOT_SUPPORT = -106    /* 功能不支持          */
} sv_spi_err_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* COMMON_SPI_H */
