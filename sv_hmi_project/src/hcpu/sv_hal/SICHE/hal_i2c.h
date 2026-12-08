/**
 * @file hal_i2c.h
 * @brief I2C硬件抽象层接口定义
 * @date 2026-07-08
 */

#ifndef HAL_I2C_H
#define HAL_I2C_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "hal_common_i2c.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_HAL_I2C extern

/** @brief 支持的寄存器地址最大长度(字节): 1=8位地址, 2=16位地址 */
#define SV_HAL_I2C_REG_ADDR_MAX_LEN     2U

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: HAL 层类型 (sv_hal_i2c_channel_t / sv_hal_i2c_config_t) 已上移至
 *     hal_common_i2c.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化I2C模块
 * @retval SV_I2C_OK 成功
 * @details 复位模块内部软件状态(各通道总线句柄/初始化标记), 应在通道初始化前调用一次;
 *          I2C 时钟与总线配置在通道初始化时按需完成
 */
EXTERN_SV_HAL_I2C sv_i2c_err_t hal_i2c_init(void);

/**
 * @brief 配置并使能单个I2C通道(时钟+总线速率/寻址/超时)
 * @param[in] cfg I2C通道配置参数 (通道在cfg中指定)
 * @return SV_I2C_OK:成功, 其他:失败
 */
EXTERN_SV_HAL_I2C sv_i2c_err_t hal_i2c_channel_init(const sv_hal_i2c_config_t *cfg);

/**
 * @brief 反初始化I2C外设
 * @param[in] physical_channel I2C物理通道
 * @return SV_I2C_OK:成功, 其他:失败
 * @note 幂等: 未初始化的通道直接返回 SV_I2C_OK
 */
EXTERN_SV_HAL_I2C sv_i2c_err_t hal_i2c_deinit(sv_hal_i2c_channel_t physical_channel);

/**
 * @brief I2C读取数据
 * @param[in]  physical_channel I2C物理通道
 * @param[in]  dev_addr         从机设备地址
 * @param[in]  reg_addr         从机器件寄存器地址 (reg_len=0 时忽略)
 * @param[in]  reg_len          寄存器地址长度(字节): 0=不带寄存器地址(顺序读),
 *                              1=8位地址, 2=16位地址(大端, 高字节在前);
 *                              非法值返回 SV_I2C_ERROR_PARAM
 * @param[out] data             接收数据缓冲区指针
 * @param[in]  len              期望读取的数据长度
 * @return 实际读取的字节数(等于len), 负数表示失败
 * @note reg_len>0 时先发起"写寄存器地址"阶段, 再在重复起始(repeated-start)条件下读取,
 *       两次操作属同一总线会话, 具备原子性;
 *       禁止用"先 hal_i2c_write(reg) 再 hal_i2c_read()"的两次调用替代,
 *       否则中间可能被其它 I2C 访问插队导致读到错误寄存器
 */
EXTERN_SV_HAL_I2C sv_int32_t hal_i2c_read(sv_hal_i2c_channel_t physical_channel,
                                          sv_uint8_t dev_addr,
                                          sv_uint16_t reg_addr,
                                          sv_uint8_t reg_len,
                                          sv_uint8_t *data,
                                          sv_uint32_t len);

/**
 * @brief I2C写入数据
 * @param[in] physical_channel I2C物理通道
 * @param[in] dev_addr         从机设备地址
 * @param[in] reg_addr         从机器件寄存器地址 (reg_len=0 时忽略)
 * @param[in] reg_len          寄存器地址长度(字节): 0=不带寄存器地址(纯字节流写),
 *                              1=8位地址, 2=16位地址(大端, 高字节在前);
 *                              非法值返回 SV_I2C_ERROR_PARAM
 * @param[in] data             待发送数据缓冲区指针
 * @param[in] len              数据长度
 * @return 实际写入的数据字节数(不含寄存器地址), 负数表示失败
 * @note reg_len>0 时内部拼接为 [寄存器地址][数据] 单次事务发送(中间无停止位),
 *       符合 EEPROM/解码器等从机的寄存器写时序
 */
EXTERN_SV_HAL_I2C sv_int32_t hal_i2c_write(sv_hal_i2c_channel_t physical_channel,
                                           sv_uint8_t dev_addr,
                                           sv_uint16_t reg_addr,
                                           sv_uint8_t reg_len,
                                           const sv_uint8_t *data,
                                           sv_uint32_t len);

#ifdef __cplusplus
}
#endif

#endif /* SV_HAL_I2C_H */
