/**
 * @file sv_tp2860_lib.h
 * @brief TP2860视频解码器驱动接口定义 (协议层, 基于I2C寄存器读写)
 * @date 2026-07-08
 */

#ifndef SV_TP2860_LIB_H
#define SV_TP2860_LIB_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_lcd.h"
#include "hal_i2c.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_TP2860_LIB            extern
#define SV_TP2860_CH_MAX                2               /**< TP2860最大通道数 */

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief TP2860写操作函数指针类型 (对接 HAL I2C)
 * @param[in] physical_channel I2C物理通道
 * @param[in] dev_addr         I2C器件地址
 * @param[in] reg_addr         器件寄存器地址 (reg_len=0 时忽略)
 * @param[in] reg_len          寄存器地址长度: 0=不带地址, 1=8位, 2=16位
 * @param[in] data             待写入数据指针
 * @param[in] len              数据长度(字节)
 * @return 实际写入字节数, 负数表示失败
 */
typedef sv_int32_t (*sv_tp2860_write_fn_t)(sv_hal_i2c_channel_t physical_channel,
                                            sv_uint8_t dev_addr,
                                            sv_uint16_t reg_addr,
                                            sv_uint8_t reg_len,
                                            const sv_uint8_t *data,
                                            sv_uint32_t len);

/**
 * @brief TP2860读操作函数指针类型 (对接 HAL I2C)
 * @param[in]  physical_channel I2C物理通道
 * @param[in]  dev_addr         I2C器件地址
 * @param[in]  reg_addr         器件寄存器地址 (reg_len=0 时忽略)
 * @param[in]  reg_len          寄存器地址长度: 0=顺序读, 1=8位, 2=16位
 * @param[out] data             接收缓冲区指针
 * @param[in]  len              期望读取长度(字节)
 * @return 实际读取字节数, 负数表示失败 (0=暂无数据)
 */
typedef sv_int32_t (*sv_tp2860_read_fn_t)(sv_hal_i2c_channel_t physical_channel,
                                           sv_uint8_t dev_addr,
                                           sv_uint16_t reg_addr,
                                           sv_uint8_t reg_len,
                                           sv_uint8_t *data,
                                           sv_uint32_t len);

/**
 * @brief TP2860驱动上下文结构体
 * @note  将独立的write/read函数指针和设备地址合并为一个结构体,
 *        便于统一管理和多实例扩展
 */
typedef struct {
    sv_tp2860_write_fn_t    write;              /**< 写操作函数指针      */
    sv_tp2860_read_fn_t     read;               /**< 读操作函数指针      */
    sv_uint8_t              dev_addr;           /**< I2C器件地址         */
    sv_hal_i2c_channel_t    physical_channel;   /**< I2C物理通道号       */
} sv_tp2860_ctx_t;

/**
 * @brief TP2860初始化配置
 */
typedef struct {
    sv_tp2860_write_fn_t    write_fn;           /**< 底层写回调 (HAL I2C)     */
    sv_tp2860_read_fn_t     read_fn;            /**< 底层读回调 (HAL I2C)     */
    sv_uint8_t              dev_addr;           /**< I2C器件地址              */
    sv_hal_i2c_channel_t    physical_channel;   /**< I2C物理通道号            */
} sv_tp2860_init_cfg_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化TP2860驱动
 * @param[in] ch  通道号 (0 ~ SV_TP2860_CH_MAX-1)
 * @param[in] cfg 初始化配置指针
 * @retval SV_LCD_OK                   成功
 * @retval SV_LCD_ERROR_PARAM          参数错误
 * @note 内部保存write/read回调和dev_addr到s_tp2860_ctx[ch]静态实例中
 */
EXTERN_SV_TP2860_LIB sv_int32_t sv_tp2860_lib_init(
    sv_uint8_t ch, const sv_tp2860_init_cfg_t *cfg);

/**
 * @brief 反初始化TP2860驱动
 * @param[in] ch  通道号 (0 ~ SV_TP2860_CH_MAX-1)
 * @retval SV_LCD_OK  成功
 */
EXTERN_SV_TP2860_LIB sv_int32_t sv_tp2860_lib_deinit(sv_uint8_t ch);

/**
 * @brief 获取TP2860驱动上下文指针
 * @param[in] ch  通道号 (0 ~ SV_TP2860_CH_MAX-1)
 * @return 上下文结构体指针 (只读, 用于查询当前配置状态)
 */
EXTERN_SV_TP2860_LIB const sv_tp2860_ctx_t *sv_tp2860_lib_get_ctx(sv_uint8_t ch);

/**
 * @brief TP2860写操作 (I2C寄存器写入)
 * @param[in] ch       通道号 (0 ~ SV_TP2860_CH_MAX-1)
 * @param[in] reg_addr 器件寄存器地址 (reg_len=0 时忽略, 此时寄存器地址由 data[0] 携带)
 * @param[in] reg_len  寄存器地址长度: 0=不带地址(地址随 data 下发),
 *                     1=8位地址, 2=16位地址; 上限 SV_HAL_I2C_REG_ADDR_MAX_LEN
 * @param[in] data     待写入数据指针
 * @param[in] len      数据长度(字节)
 * @return 实际写入字节数(不含寄存器地址字节), 负数表示失败
 * @note reg_len>0 时由 HAL 拼接为 [寄存器地址][数据] 单次事务发送(中间无停止位)
 */
EXTERN_SV_TP2860_LIB sv_int32_t sv_tp2860_lib_write(
    sv_uint8_t ch, sv_uint16_t reg_addr, sv_uint8_t reg_len,
    const sv_uint8_t *data, sv_uint32_t len);

/**
 * @brief TP2860读操作 (I2C寄存器读取)
 * @param[in]  ch       通道号 (0 ~ SV_TP2860_CH_MAX-1)
 * @param[in]  reg_addr 器件寄存器地址 (reg_len=0 时忽略: 顺序读当前寄存器指针)
 * @param[in]  reg_len  寄存器地址长度: 0=顺序读, 1=8位地址, 2=16位地址
 * @param[out] data     接收缓冲区指针
 * @param[in]  len      期望读取长度(字节)
 * @return 实际读取字节数, 负数表示失败 (0=暂无数据)
 * @note reg_len>0 时由 HAL 以"写寄存器地址 + 重复起始读"复合事务一次完成, 具备原子性
 */
EXTERN_SV_TP2860_LIB sv_int32_t sv_tp2860_lib_read(
    sv_uint8_t ch, sv_uint16_t reg_addr, sv_uint8_t reg_len,
    sv_uint8_t *data, sv_uint32_t len);

#ifdef __cplusplus
}
#endif

#endif /* SV_TP2860_LIB_H */
