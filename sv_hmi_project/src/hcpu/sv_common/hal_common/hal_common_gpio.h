/**
 * @file hal_common_gpio.h
 * @brief GPIO HAL层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 */

#ifndef HAL_COMMON_GPIO_H
#define HAL_COMMON_GPIO_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_gpio.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_HAL_COMMON_GPIO extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief HAL层GPIO引脚配置结构体
 * @note 统一使用编号方式标识GPIO引脚, 完全规避不同芯片管脚定义影响
 */
typedef struct {
    sv_uint32_t                 gpio_pin;           /* GPIO引脚总编号，统一标识 */
    sv_gpio_mode_t              gpio_mode;          /* GPIO模式 */
    sv_gpio_pull_t              gpio_pull;          /* 上下拉配置 */
    sv_gpio_level_t             gpio_level;         /* 初始电平 */
    sv_gpio_out_type_t          gpio_out_type;      /* 输出类型 */
    sv_gpio_alternate_func_t    gpio_alternate_func;/* 复用功能编号，当mode为SV_GPIO_MODE_ALTERNATE时有效 */
} sv_hal_gpio_config_t;

/**
 * @brief HAL层GPIO引脚映射表项 (编译期静态表 s_hal_gpio_map[] 的元素类型)
 * @note 记录引脚的PAD寄存器/控制器/组内编号, 以及该引脚可用的复用功能项数组
 *       (不含平台类型, 平台寄存器宏仅在 hal_gpio_cfg.c 的静态表初始化中使用)
 */
typedef struct {
    sv_uint32_t pin_id;                                 /* BSP层端口 */
    sv_uint32_t gpio_reg;                               /* HPM: IOC_PAD_xxx; SF32LB: PAD_xxx */
    void *gpio_conter_type;                             /* HPM: HPM_GPIO0/BGPIO/PGPIO; SF32LB: hwp_gpio1/hwp_gpio2 */
    sv_uint32_t gpio_pin_group;                         /* HPM: GPIO_DI_GPIOA...; SF32LB: 0=GPIOA, 1=GPIOB */
    sv_uint32_t gpio_pin_number;                        /* 组内引脚编号 0~N */
    sv_uint8_t  item_count;                             /* 功能项数量 */
    const sv_gpio_alternate_func_item_t *func_items;    /* 功能项数组 */
} hal_gpio_map_t;

#ifdef __cplusplus
}
#endif

#endif /* HAL_COMMON_GPIO_H */
