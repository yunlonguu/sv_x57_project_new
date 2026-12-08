/**
 * @file hal_spi.h
 * @brief SPI硬件抽象层接口定义
 * @date 2026-08-31
 */

#ifndef HAL_SPI_H
#define HAL_SPI_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "hal_common_spi.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_HAL_SPI extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: HAL 层类型 (sv_hal_spi_channel_t / sv_hal_spi_config_t)
 *     已上移至 hal_common_spi.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化SPI模块
 * @retval SV_SPI_OK 成功
 * @details 复位模块内部软件状态(各通道总线/从设备句柄与初始化标记),
 *          应在通道初始化前调用一次;
 *          SPI 时钟与总线/设备配置由 hal_spi_channel_init 按通道完成
 */
EXTERN_SV_HAL_SPI sv_spi_err_t hal_spi_init(void);

/**
 * @brief 配置并使能单个SPI通道(时钟+总线+从设备+模式/速率/位宽)
 * @param[in] cfg SPI通道配置参数 (通道在cfg中指定)
 * @return SV_SPI_OK:成功, 其他:失败
 * @note 完成 校验配置 → 使能时钟 → 查找总线 → 查找/挂载从设备 → 打开设备 → 配置模式/速率/位宽
 * @note 幂等: 已初始化的通道重复调用直接返回 SV_SPI_OK, 配置变更需先 deinit
 */
EXTERN_SV_HAL_SPI sv_spi_err_t hal_spi_channel_init(const sv_hal_spi_config_t *cfg);

/**
 * @brief 反初始化SPI外设
 * @param[in] physical_channel SPI物理通道
 * @return SV_SPI_OK:成功, 其他:失败
 * @note 幂等: 未初始化的通道直接返回 SV_SPI_OK
 */
EXTERN_SV_HAL_SPI sv_spi_err_t hal_spi_deinit(sv_hal_spi_channel_t physical_channel);

/**
 * @brief SPI读取数据 (半双工, 只接收)
 * @param[in]  physical_channel SPI物理通道
 * @param[out] data             接收数据缓冲区指针
 * @param[in]  len              期望读取的数据长度
 * @return 实际读取的字节数, 负数表示失败
 * @note 调用前须先 hal_spi_channel_init(), 未初始化返回 SV_SPI_ERROR_NOT_INIT
 */
EXTERN_SV_HAL_SPI sv_int32_t hal_spi_read(sv_hal_spi_channel_t physical_channel,
                                          sv_uint8_t *data,
                                          sv_uint32_t len);

/**
 * @brief SPI写入数据 (半双工, 只发送)
 * @param[in] physical_channel SPI物理通道
 * @param[in] data             待发送数据缓冲区指针
 * @param[in] len              数据长度
 * @return 实际写入的字节数, 负数表示失败
 * @note 调用前须先 hal_spi_channel_init(), 未初始化返回 SV_SPI_ERROR_NOT_INIT
 */
EXTERN_SV_HAL_SPI sv_int32_t hal_spi_write(sv_hal_spi_channel_t physical_channel,
                                           const sv_uint8_t *data,
                                           sv_uint32_t len);

/**
 * @brief SPI全双工传输 (同时收发, 字节数相同)
 * @param[in]  physical_channel SPI物理通道
 * @param[in]  tx_data          待发送数据缓冲区指针
 * @param[out] rx_data          接收数据缓冲区指针
 * @param[in]  len              传输长度(字节)
 * @return 实际传输的字节数, 负数表示失败
 * @note 调用前须先 hal_spi_channel_init(), 未初始化返回 SV_SPI_ERROR_NOT_INIT
 * @note data_width > 8 时, len 应为 (data_width/8) 的整数倍
 */
EXTERN_SV_HAL_SPI sv_int32_t hal_spi_transfer(sv_hal_spi_channel_t physical_channel,
                                              const sv_uint8_t *tx_data,
                                              sv_uint8_t *rx_data,
                                              sv_uint32_t len);

#ifdef __cplusplus
}
#endif

#endif /* HAL_SPI_H */
