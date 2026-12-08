/**
 * @file hal_common_i2c.h
 * @brief I2C HAL层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 */

#ifndef HAL_COMMON_I2C_H
#define HAL_COMMON_I2C_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_i2c.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_HAL_COMMON_I2C extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief HAL层I2C通道枚举
 * @note  通道号与芯片I2C硬件编号一一对应: 通道N → I2C N → RT-Thread设备 "i2cN"
 * @note  SF32LB58X HCPU 无 I2C0 硬件 (RT-Thread 仅注册 i2c1 ~ i2c6),
 *        故 SV_HAL_I2C_CHANNEL_0 无对应设备, 初始化会失败
 */
typedef enum {
    SV_HAL_I2C_CHANNEL_0 = 0,
    SV_HAL_I2C_CHANNEL_1 = 1,
    SV_HAL_I2C_CHANNEL_2 = 2,
    SV_HAL_I2C_CHANNEL_3 = 3,
    SV_HAL_I2C_CHANNEL_4 = 4,
    SV_HAL_I2C_CHANNEL_5 = 5,
    SV_HAL_I2C_CHANNEL_6 = 6,
    SV_HAL_I2C_CHANNEL_MAX
} sv_hal_i2c_channel_t;

/**
 * @brief HAL层I2C配置结构体
 */
typedef struct {
    sv_hal_i2c_channel_t    physical_channel;   /* I2C物理通道号          */
    sv_i2c_speed_mode_t     speed_mode;     /* 速度模式               */
    sv_i2c_addressing_t     addressing;     /* 寻址模式               */
    sv_uint32_t             timeout_ms;     /* 超时时间(毫秒)         */
} sv_hal_i2c_config_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* HAL_COMMON_I2C_H */
