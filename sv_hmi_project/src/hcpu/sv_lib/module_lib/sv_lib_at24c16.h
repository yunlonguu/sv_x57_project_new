/**
 * @file sv_lib_at24c16.h
 * @brief AT24C16 EEPROM 芯片驱动接口定义 (协议层, 基于I2C寄存器读写)
 * @date 2026-09-28
 * @note 独立库, 不与 AT24C08 共享底层
 *       库只做芯片自身协议 (页拆分 + 片内地址编码 + 容量防御);
 *       I2C 外设初始化由 BSP/上层负责, 库不初始化任何外设;
 *       本库为单实例 (一块板通常只挂一片 EEPROM), 不使用逻辑通道号;
 *       多片拼接请在 BSP 侧按 "不同 I2C 通道/器件地址" 分别接入
 */

#ifndef SV_LIB_AT24C16_H
#define SV_LIB_AT24C16_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_nvm.h"
#include "hal_i2c.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_AT24C16_LIB           extern

/** @brief AT24C16 7位器件地址基址 (A3~A0 = 0) */
#define SV_LIB_AT24C16_DEV_ADDR_BASE    0x50U
/** @brief 器件地址中承载片内地址高3位的位掩码 (A2~A0) */
#define SV_LIB_AT24C16_DEV_ADDR_MASK    0x07U
/** @brief 单片容量 (字节) / 页大小 (字节) */
#define SV_LIB_AT24C16_TOTAL_SIZE       2048U
#define SV_LIB_AT24C16_PAGE_SIZE        16U

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief AT24C16写操作函数指针类型 (对接 HAL I2C)
 * @param[in] physical_channel I2C物理通道
 * @param[in] dev_addr         I2C器件地址 (含片内地址高3位)
 * @param[in] reg_addr         器件寄存器地址 (reg_len=0 时忽略)
 * @param[in] reg_len          寄存器地址长度: 0=不带地址, 1=8位, 2=16位
 * @param[in] data             待写入数据指针
 * @param[in] len              数据长度(字节)
 * @return 实际写入字节数(不含寄存器地址), 负数表示失败
 */
typedef sv_int32_t (*sv_at24c16_write_fn_t)(sv_hal_i2c_channel_t physical_channel,
                                            sv_uint8_t dev_addr,
                                            sv_uint16_t reg_addr,
                                            sv_uint8_t reg_len,
                                            const sv_uint8_t *data,
                                            sv_uint32_t len);

/**
 * @brief AT24C16读操作函数指针类型 (对接 HAL I2C)
 * @param[in]  physical_channel I2C物理通道
 * @param[in]  dev_addr         I2C器件地址 (含片内地址高3位)
 * @param[in]  reg_addr         器件寄存器地址 (reg_len=0 时忽略)
 * @param[in]  reg_len          寄存器地址长度: 0=顺序读, 1=8位, 2=16位
 * @param[out] data             接收缓冲区指针
 * @param[in]  len              期望读取长度(字节)
 * @return 实际读取字节数, 负数表示失败 (0=暂无数据)
 */
typedef sv_int32_t (*sv_at24c16_read_fn_t)(sv_hal_i2c_channel_t physical_channel,
                                           sv_uint8_t dev_addr,
                                           sv_uint16_t reg_addr,
                                           sv_uint8_t reg_len,
                                           sv_uint8_t *data,
                                           sv_uint32_t len);

/**
 * @brief AT24C16驱动上下文结构体 (静态单实例)
 */
typedef struct {
    sv_at24c16_write_fn_t   write;              /**< 写操作函数指针      */
    sv_at24c16_read_fn_t    read;               /**< 读操作函数指针      */
    sv_uint8_t              dev_addr;           /**< I2C器件地址         */
    sv_hal_i2c_channel_t    physical_channel;   /**< I2C物理通道号       */
} sv_at24c16_ctx_t;

/**
 * @brief AT24C16初始化配置
 */
typedef struct {
    sv_at24c16_write_fn_t   write_fn;           /**< 底层写回调 (HAL I2C)     */
    sv_at24c16_read_fn_t    read_fn;            /**< 底层读回调 (HAL I2C)     */
    sv_uint8_t              dev_addr;           /**< I2C器件地址 (基址)       */
    sv_hal_i2c_channel_t    physical_channel;   /**< I2C物理通道号            */
} sv_at24c16_init_cfg_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化AT24C16驱动 (单实例)
 * @param[in] cfg 初始化配置指针
 * @retval SV_NVM_OK                   成功
 * @retval SV_NVM_ERROR_PARAM          参数错误
 * @note 只保存 write/read 回调和 dev_addr 到 s_at24c16_ctx 静态实例中,
 *       不初始化任何外设 (I2C 总线由 BSP/上层先初始化)
 */
EXTERN_SV_AT24C16_LIB sv_int32_t sv_lib_at24c16_init(
    const sv_at24c16_init_cfg_t *cfg);

/**
 * @brief 反初始化AT24C16驱动
 * @retval SV_NVM_OK  成功
 */
EXTERN_SV_AT24C16_LIB sv_int32_t sv_lib_at24c16_deinit(void);

/**
 * @brief 获取AT24C16驱动上下文指针
 * @return 上下文结构体指针 (只读, 用于查询当前配置状态)
 */
EXTERN_SV_AT24C16_LIB const sv_at24c16_ctx_t *sv_lib_at24c16_get_ctx(void);

/**
 * @brief AT24C16写操作 (I2C寄存器写入, 内部按16字节页边界拆分)
 * @param[in] reg_addr 片内起始地址(偏移): 低11位有效 (0~2047);
 *                     高3位由库合入总线器件地址(A2~A0)
 * @param[in] reg_len  寄存器地址长度(字节): 必须为 1 (页对齐依赖地址字节)
 * @param[in] data     待写入数据指针
 * @param[in] len      数据长度(字节)
 * @return >0 实际写入字节数; <0 失败 (SV_NVM_ERROR_*)
 * @note 地址或 地址+长度 超出单片容量(2KB)返回 SV_NVM_ERROR_ADDR_OUT_RANGE
 */
EXTERN_SV_AT24C16_LIB sv_int32_t sv_lib_at24c16_write(
    sv_uint16_t reg_addr, sv_uint8_t reg_len,
    const sv_uint8_t *data, sv_uint32_t len);

/**
 * @brief AT24C16读操作 (I2C寄存器读取)
 * @param[in]  reg_addr 片内起始地址(偏移): 低11位有效 (0~2047)
 * @param[in]  reg_len  寄存器地址长度(字节): 1=8位地址(本芯片常用),
 *                      0=不带地址(顺序读当前指针)
 * @param[out] data     接收缓冲区指针
 * @param[in]  len      期望读取长度(字节)
 * @return >0 实际读取字节数; <0 失败 (SV_NVM_ERROR_*)
 * @note 由 HAL 以"写地址 + 重复起始读"复合事务一次完成, 具备原子性
 */
EXTERN_SV_AT24C16_LIB sv_int32_t sv_lib_at24c16_read(
    sv_uint16_t reg_addr, sv_uint8_t reg_len,
    sv_uint8_t *data, sv_uint32_t len);

#ifdef __cplusplus
}
#endif

#endif /* SV_LIB_AT24C16_H */
