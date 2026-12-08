/**
 * @file hal_gpio_cfg.h
 * @brief GPIO引脚映射表查询接口定义
 * @note 基于编译期静态表 s_hal_gpio_map[] 提供引脚信息查询, 上层 BSP 通过这些接口获取
 *       引脚的寄存器地址、GPIO组号、组内编号、复用功能编号等, 用于统一 GPIO 初始化流程
 */

#ifndef HAL_GPIO_CFG_H
#define HAL_GPIO_CFG_H

/** @brief HAL层GPIO引脚映射表函数导出声明 */
#define EXTERN_SV_HAL_GPIO_CFG extern

#include "common_log.h"
#include "common_typedefs.h"
#include "hal_common_gpio.h"


/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: HAL 层类型 (sv_hal_gpio_config_t / hal_gpio_map_t) 已上移至
 *     hal_common_gpio.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 获取引脚映射表最大容量
 * @retval 映射表条目数 (IO_IN_PIN_MAP_SIZE)
 */
EXTERN_SV_HAL_GPIO_CFG sv_uint8_t hal_gpio_get_pin_max(void);

/**
 * @brief 获取引脚BSP层端口号
 * @param[in] pin 映射表索引
 * @retval pin_id BSP层端口号
 * @retval -1 pin超出映射表范围
 */
EXTERN_SV_HAL_GPIO_CFG sv_uint8_t hal_gpio_get_pin_number(const sv_uint32_t pin);

/**
 * @brief 获取引脚PAD寄存器地址
 * @param[in] pin 映射表索引
 * @retval gpio_reg PAD/IOC寄存器地址
 * @retval -1 pin超出映射表范围
 */
EXTERN_SV_HAL_GPIO_CFG sv_uint16_t hal_gpio_get_pin_reg(const sv_uint32_t pin);

/**
 * @brief 获取引脚所属GPIO控制器基地址
 * @param[in] pin 映射表索引
 * @retval 非NULL GPIO控制器基地址指针
 * @note 返回值可直接用于 HAL 寄存器操作
 */
EXTERN_SV_HAL_GPIO_CFG void *hal_gpio_get_pin_conter_type(const sv_uint32_t pin);

/**
 * @brief 获取引脚所属GPIO组
 * @param[in] pin 映射表索引
 * @retval GPIO组号（由平台实现定义）
 */
EXTERN_SV_HAL_GPIO_CFG sv_uint8_t hal_gpio_get_pin_group(const sv_uint32_t pin);

/**
 * @brief 获取引脚在GPIO组内的编号
 * @param[in] pin 映射表索引
 * @retval 组内引脚编号 (0~N)
 */
EXTERN_SV_HAL_GPIO_CFG sv_uint8_t hal_gpio_get_gpio_pin_number(const sv_uint32_t pin);

/**
 * @brief 根据复用功能查找对应的AF编号
 * @param[in] pin 映射表索引指针
 * @param[in] alternate_func 目标复用功能
 * @param[out] alt_num 匹配成功时输出AF复用编号
 * @retval 0 查表完成 (匹配或未匹配到均返回0)
 * @retval -1 pin超出映射表范围
 * @note 内部遍历 pin_map->func_items[] 按 func 字段匹配, 匹配成功则写入 *alt_num
 */
EXTERN_SV_HAL_GPIO_CFG sv_int8_t hal_gpio_get_fun_ctl_config(const sv_uint32_t *pin, sv_gpio_alternate_func_t alternate_func, sv_uint16_t *alt_num);

#endif