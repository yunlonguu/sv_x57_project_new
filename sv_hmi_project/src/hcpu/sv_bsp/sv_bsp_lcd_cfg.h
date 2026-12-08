/**
 * @file sv_bsp_lcd_cfg.h
 * @brief LCD 板级(BSP)配置头文件
 * @details 定义 LCD 屏参默认配置、引脚映射表及查询接口, 供 sv_bsp_lcd.c 使用
 * @note 本文件仅声明 BSP 层所需的板级配置与引脚映射, 不涉及 App/Server 层逻辑
 */

#ifndef SV_BSP_LCD_CFG_H
#define SV_BSP_LCD_CFG_H

#ifdef __cplusplus
extern "C" {
#endif

/* 标准库/公共类型 */
#include "common_typedefs.h"
#include "common_lcd.h"
#include "bsp_common_lcd.h"
#include "common_gpio.h"

/* HAL 层驱动 */
#include "hal_i2c.h"
#include "hal_uart.h"

/* 屏参默认配置查询接口声明(避免循环依赖) */
#define EXTERN_SV_BSP_LCD_CFG extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: BSP 层类型 (sv_bsp_lcd_pin_t / sv_bsp_lcd_pin_map_t /
 *     sv_bsp_lcd_video_pin_t / sv_bsp_lcd_video_pin_map_t)
 *     已上移至 bsp_common_lcd.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 根据LCD接口类型查询引脚映射表
 * @param[in] interface LCD接口类型 (输入)
 * @return 引脚映射表指针，NULL表示不支持该接口类型
 * @note 供BSP层 sv_bsp_lcd_config() 遍历引脚并调用 hal_gpio_init()
 */
EXTERN_SV_BSP_LCD_CFG const sv_bsp_lcd_pin_map_t *sv_bsp_lcd_cfg_get_pin_map(sv_lcd_interface_t interface);

/**
 * @brief 根据视频通道号查询引脚映射表
 * @param[in] video_ch 视频通道号(0=CH1, 1=CH2) (输入)
 * @return 视频引脚映射表指针，NULL表示不支持该通道
 * @note 视频通道0/1 各自独立一组BT656引脚, video_count=1只配通道0, =2配通道0+1
 */
EXTERN_SV_BSP_LCD_CFG const sv_bsp_lcd_video_pin_map_t *sv_bsp_lcd_cfg_get_video_pin_map(sv_uint8_t video_ch);

#ifdef __cplusplus
}
#endif

#endif /* SV_BSP_LCD_CFG_H */
