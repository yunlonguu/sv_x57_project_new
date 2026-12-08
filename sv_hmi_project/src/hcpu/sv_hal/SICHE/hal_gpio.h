/**
 * @file hal_gpio.h
 * @brief MCU GPIO抽象层接口定义
 * @author 
 * @date 2026-01-12
 */

#ifndef HAL_GPIO_H
#define HAL_GPIO_H
#include "common_log.h"
#include "sv_bsp_common_cfg.h"
#include "hal_common_gpio.h"
#include "common_io_in.h"   /* sv_io_in_err_t: HAL GPIO 接口统一返回码 */

#ifdef __cplusplus
extern "C" {
#endif

#define SV_GPIO_FUN_CTL_GPIO        0
#define SV_GPIO_FUN_CTL_TIMER       1

/** @brief HAL层GPIO函数导出声明 */
#define EXTERN_SV_HAL_GPIO          extern

/* 注: HAL 层类型 (sv_hal_gpio_config_t / hal_gpio_map_t) 已上移至
 *     hal_common_gpio.h, 本文件不再重复定义。 */

/**
 * @brief 初始化GPIO引脚
 * @param cfg GPIO配置参数
 * @retval SV_IO_IN_OK             成功
 * @retval SV_IO_IN_ERROR_PARAM    参数为空
 * @retval SV_IO_IN_ERROR          其他错误
 */
EXTERN_SV_HAL_GPIO sv_io_in_err_t hal_gpio_init(const sv_hal_gpio_config_t *cfg);

/**
 * @brief 反初始化GPIO引脚
 * @param pin GPIO引脚信息
 * @retval SV_IO_IN_OK             成功
 * @retval SV_IO_IN_ERROR          未找到引脚
 */
EXTERN_SV_HAL_GPIO sv_io_in_err_t hal_gpio_deinit_pin(const sv_uint32_t pin);

/**
 * @brief 设置GPIO引脚输出电平
 * @param pin GPIO引脚信息
 * @param level 电平状态：高/低
 * @retval SV_IO_IN_OK             成功
 * @retval SV_IO_IN_ERROR_PARAM    参数为空
 */
EXTERN_SV_HAL_GPIO sv_io_in_err_t hal_gpio_set_level(const sv_uint32_t *pin, sv_gpio_level_t level);

/**
 * @brief 读取GPIO引脚输入电平（数据类函数）
 * @param pin GPIO引脚信息
 * @return >=0: 电平状态 (0=低, 1=高), SV_IO_IN_ERROR(-400): 失败
 */
EXTERN_SV_HAL_GPIO sv_int8_t hal_gpio_get_level(const sv_uint32_t *pin);

/**
 * @brief 翻转GPIO引脚输出电平
 * @param pin GPIO引脚信息
 * @retval SV_IO_IN_OK             成功
 * @retval SV_IO_IN_ERROR_PARAM    参数为空
 */
EXTERN_SV_HAL_GPIO sv_io_in_err_t hal_gpio_toggle_level(const sv_uint32_t *pin);

#ifdef __cplusplus
}
#endif

#endif /* HAL_GPIO_H */
