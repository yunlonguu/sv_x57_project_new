/**
 * @file sv_bsp_lcd.h
 * @brief LCD板级支持包接口定义
 * @date 2026-06-08
 */

#ifndef SV_BSP_LCD_H
#define SV_BSP_LCD_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_lcd.h"
#include "bsp_common_lcd.h"
#include "sv_bsp_lcd_cfg.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_LCD extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: BSP 层类型 (sv_bsp_lcd_video_hw_ch_cfg_t / sv_bsp_lcd_board_cfg_t /
 *     sv_bsp_lcd_default_cfg_t)
 *     已上移至 bsp_common_lcd.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 获取板载默认 LCD 配置（屏参 + 视频通道）
 * @return 板载默认配置指针 (静态 const 数据, 不可修改)
 * @note 描述当前 PCB 板上实际连接的 LCD 面板和视频解码器
 *       如需自定义: memcpy 到局部变量, 修改后再传 sv_bsp_lcd_config()
 */
EXTERN_SV_BSP_LCD const sv_bsp_lcd_default_cfg_t *sv_bsp_lcd_get_default_cfg(void);

/**
 * @brief 获取板载硬件通道配置（解码器类型/通信方式）
 * @return 板载硬件通道配置指针 (静态 const 数据, 不可修改)
 * @note 描述当前 PCB 板上每个视频通道使用的解码器类型和通信参数
 *       供 sv_bsp_lcd_config() 内部调用以初始化解码器芯片
 */
EXTERN_SV_BSP_LCD const sv_bsp_lcd_board_cfg_t *sv_bsp_lcd_get_board_cfg(void);

/**
 * @brief 配置LCD模块
 * @param[in] lcd_cfg LCD全量配置指针 (输入)
 * @retval SV_LCD_OK 成功
 * @retval SV_LCD_ERROR_PARAM 参数为空
 * @retval SV_LCD_ERROR_HARDWARE HAL层初始化失败
 * @note 屏参初始化 + 逐通道视频初始化（内部调用 sv_bsp_lcd_video_ch_init）
 */
EXTERN_SV_BSP_LCD sv_lcd_err_t sv_bsp_lcd_config(sv_bsp_lcd_default_cfg_t *lcd_cfg);

/**
 * @brief 反初始化LCD模块
 * @retval SV_LCD_OK 成功
 * @retval SV_LCD_ERROR_NOT_INITIALIZED 未初始化
 * @note 逆序清理：HAL_LCD → 各通道 视频 + 解码器 → 引脚
 */
EXTERN_SV_BSP_LCD sv_lcd_err_t sv_bsp_lcd_deinit(void);

/**
 * @brief 打开LCD显示
 * @param[in] lcd_ch LCD通道选择 (输入)
 * @retval SV_LCD_OK 成功
 * @retval SV_LCD_ERROR_PARAM 通道参数无效
 */
EXTERN_SV_BSP_LCD sv_lcd_err_t sv_bsp_lcd_open(sv_uint8_t lcd_ch);

/**
 * @brief 关闭LCD显示
 * @param[in] lcd_ch LCD通道选择 (输入)
 * @retval SV_LCD_OK 成功
 * @retval SV_LCD_ERROR_PARAM 通道参数无效
 */
EXTERN_SV_BSP_LCD sv_lcd_err_t sv_bsp_lcd_close(sv_uint8_t lcd_ch);

/**
 * @brief 打开UI
 * @param[in] ui_ch UI通道选择 (输入)
 * @retval SV_LCD_OK 成功
 * @retval SV_LCD_ERROR_PARAM 通道参数无效
 * @note BSP层映射到HAL层UI图层
 */
EXTERN_SV_BSP_LCD sv_lcd_err_t sv_bsp_lcd_ui_open(sv_lcd_ui_ch_t ui_ch);

/**
 * @brief 关闭UI
 * @param[in] ui_ch UI通道选择 (输入)
 * @retval SV_LCD_OK 成功
 * @retval SV_LCD_ERROR_PARAM 通道参数无效
 */
EXTERN_SV_BSP_LCD sv_lcd_err_t sv_bsp_lcd_ui_close(sv_lcd_ui_ch_t ui_ch);

/**
 * @brief 打开视频
 * @param[in] video_ch 视频通道选择 (输入)
 * @retval SV_LCD_OK 成功
 * @retval SV_LCD_ERROR_PARAM 通道参数无效
 * @note BSP层根据video_ch映射到HAL层对应视频图层
 *       SV_LCD_VIDEO_CH1 → hal_lcd_video_open(SV_LCD_VIDEO_CH1)
 *       SV_LCD_VIDEO_CH2 → hal_lcd_video_open(SV_LCD_VIDEO_CH2)
 *       SV_LCD_VIDEO_ALL → 两个视频图层全部打开
 */
EXTERN_SV_BSP_LCD sv_lcd_err_t sv_bsp_lcd_video_open(sv_lcd_video_ch_t video_ch);

/**
 * @brief 关闭视频
 * @param[in] video_ch 视频通道选择 (输入)
 * @retval SV_LCD_OK 成功
 * @retval SV_LCD_ERROR_PARAM 通道参数无效
 */
EXTERN_SV_BSP_LCD sv_lcd_err_t sv_bsp_lcd_video_close(sv_lcd_video_ch_t video_ch);



#ifdef __cplusplus
}
#endif

#endif /* SV_BSP_LCD_H */
