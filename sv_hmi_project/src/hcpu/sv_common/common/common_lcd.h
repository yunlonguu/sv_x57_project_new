/**
 * @file common_lcd.h
 * @brief LCD(液晶显示) 通用层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 * @note 本文件只定义与芯片无关的 LCD 公共类型(接口 / 像素格式 / 视频制式 / 通道 /
 *       屏参与时序 / 通道配置表 / 错误码), 各层 (HAL/BSP/Server/App) 统一复用
 */

#ifndef COMMON_LCD_H
#define COMMON_LCD_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_COMMON_LCD extern

/** @brief LCD通道最大数量 */
#define SV_LCD_CH_MAX           2

/** @brief UI通道最大数量 (注意: 与 sv_lcd_ui_ch_t 的枚举边界值 SV_LCD_UI_CH_MAX 区分) */
#define SV_LCD_UI_CH_COUNT      2

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief LCD接口类型
 */
typedef enum {
    SV_LCD_IF_NONE = 0,             /* 无接口 */
    SV_LCD_IF_RGB ,             /* RGB并行接口 */
    SV_LCD_IF_MIPI,                /* MIPI DSI接口 */
    SV_LCD_IF_LVDS,                /* LVDS接口     */
    SV_LCD_IF_MAX                  /* 接口类型总数  */
} sv_lcd_interface_t;

/**
 * @brief LCD像素格式
 */
typedef enum {
    SV_LCD_FORMAT_RGB565 = 0,      /* RGB565格式    */
    SV_LCD_FORMAT_ARGB8888,        /* ARGB8888格式  */
    SV_LCD_FORMAT_BGRA8888,        /* BGRA8888格式  */
    SV_LCD_FORMAT_MAX              /* 格式总数       */
} sv_lcd_pixel_format_t;

/**
 * @brief 视频输入格式（模拟视频制式）
 */
typedef enum {
    SV_VIDEO_FORMAT_PAL  = 0,      /* PAL制式         */
    SV_VIDEO_FORMAT_NTSC,          /* NTSC制式        */
    SV_VIDEO_FORMAT_AHD,           /* AHD高清制式      */
    SV_VIDEO_FORMAT_MAX            /* 制式总数         */
} sv_video_format_t;

/**
 * @brief 视频层像素格式（区别于UI层 sv_lcd_pixel_format_t）
 */
typedef enum {
    SV_VIDEO_PIXEL_FORMAT_YUV422 = 0,   /* YUV422格式   */
    SV_VIDEO_PIXEL_FORMAT_YUV420,       /* YUV420格式   */
    SV_VIDEO_PIXEL_FORMAT_RGB565,       /* RGB565格式   */
    SV_VIDEO_PIXEL_FORMAT_MAX           /* 格式总数     */
} sv_video_pixel_format_t;

/**
 * @brief 视频解码器类型
 */
typedef enum {
    SV_VIDEO_DECODER_NONE   = 0,   /* 无解码芯片     */
    SV_VIDEO_DECODER_TP2860,       /* TP2860解码器   */
    SV_VIDEO_DECODER_MAX           /* 解码器总数       */
} sv_video_decoder_t;

/**
 * @brief 视频解码器通信方式
 * @note 解码器与主控之间的通信接口类型
 */
typedef enum {
    SV_LCD_DECODER_COMM_I2C  = 0,   /* I2C 通信方式   */
    SV_LCD_DECODER_COMM_UART = 1    /* UART 通信方式  */
} sv_lcd_decoder_comm_t;

/**
 * @brief 视频通道选择
 * @note 用户视角无图层概念，通过通道号区分视频源
 */
typedef enum {
    SV_LCD_VIDEO_CH1 = 0,          /* 视频通道1 */
    SV_LCD_VIDEO_CH2,              /* 视频通道2 */
    SV_LCD_VIDEO_ALL,              /* 全部视频通道 */
    SV_LCD_VIDEO_CH_MAX            /* 通道总数 */
} sv_lcd_video_ch_t;

/**
 * @brief UI通道选择
 * @note 用户视角无图层概念，通过通道号区分UI源
 */
typedef enum {
    SV_LCD_UI_CH0 = 0,             /* UI通道0 */
    SV_LCD_UI_CH1,                 /* UI通道1 */
    SV_LCD_UI_ALL,                 /* 全部UI通道 */
    SV_LCD_UI_CH_MAX               /* 通道总数 */
} sv_lcd_ui_ch_t;

/**
 * @brief LCD错误码 (范围: -100 ~ -199)
 */
typedef enum {
    SV_LCD_OK                   = 0,    /* 操作成功               */
    SV_LCD_ERROR                = -100, /* 通用错误               */
    SV_LCD_ERROR_TIMEOUT        = -101, /* 超时错误               */
    SV_LCD_ERROR_PARAM          = -102, /* 参数错误               */
    SV_LCD_ERROR_NOT_SUPPORTED  = -103, /* 不支持的操作           */
    SV_LCD_ERROR_BUSY           = -104, /* 设备忙                 */
    SV_LCD_ERROR_NOT_INITIALIZED = -105,/* 未初始化               */
    SV_LCD_ERROR_CONFIG_INVALID = -106, /* 配置信息无效           */
    SV_LCD_ERROR_HARDWARE       = -107  /* 硬件错误               */
} sv_lcd_err_t;

/**
 * @brief LCD时序参数结构体
 * @note H:水平方向, V:垂直方向; fp=前廊, bp=后廊, sync=同步脉冲宽度
 *
 *   水平时序示意:
 *   |<────── H total ──────>|
 *   | h_bp | h_sync | h_fp | h_active |
 *
 *   垂直时序示意:
 *   |<────── V total ──────>|
 *   | v_bp | v_sync | v_fp | v_active |
 */
typedef struct {
    sv_uint32_t             pixel_clock;    /* 像素时钟频率(Hz)       */
    sv_uint16_t             h_active;       /* 水平有效像素            */
    sv_uint16_t             h_fp;           /* 水平前廊(HSYNC到有效)   */
    sv_uint16_t             h_bp;           /* 水平后廊(有效到HSYNC)   */
    sv_uint16_t             h_sync;         /* 水平同步脉冲宽度(HSPW)  */
    sv_uint16_t             v_active;       /* 垂直有效行              */
    sv_uint16_t             v_fp;           /* 垂直前廊(VSYNC到有效)   */
    sv_uint16_t             v_bp;           /* 垂直后廊(有效到VSYNC)   */
    sv_uint16_t             v_sync;         /* 垂直同步脉冲宽度(VSPW)  */
} sv_lcd_timing_t;

/**
 * @brief LCD屏参配置结构体
 */
typedef struct {
    sv_lcd_interface_t      interface;      /* LCD接口类型            */
    sv_uint16_t             width;          /* 显示宽度                */
    sv_uint16_t             height;         /* 显示高度                */
    sv_lcd_pixel_format_t   format;         /* 像素格式                */
    sv_lcd_timing_t         timing;         /* 屏时序参数              */
} sv_lcd_config_t;

/**
 * @brief UI图层配置结构体（不含时序参数）
 * @note 区别于 sv_lcd_config_t，UI overlay 层无需屏时序
 */
typedef struct {
    sv_lcd_interface_t      interface;      /* LCD接口类型            */
    sv_uint16_t             width;          /* UI显示宽度             */
    sv_uint16_t             height;         /* UI显示高度             */
    sv_lcd_pixel_format_t   format;         /* 像素格式               */
} sv_lcd_ui_config_t;

/**
 * @brief 视频配置结构体（全局共享，用于兼容旧接口）
 * @note 描述视频输入源的格式、显示像素格式和解码器类型
 */
typedef struct {
    sv_video_format_t       format;         /* 视频制式(PAL/NTSC)     */
    sv_video_pixel_format_t pixel_format;   /* 显示像素格式           */
    sv_video_decoder_t      decoder;        /* 解码器类型             */
} sv_video_config_t;

/**
 * @brief 单路视频通道配置结构体（每通道独立）
 * @note 对标 NVM 的 sv_server_nvm_param_item_t，每通道独立管理
 *       CH1 可配 PAL+TP2860，CH2 可配 NTSC+TP2860，互不影响
 */
typedef struct {
    sv_lcd_video_ch_t       channel;        /* 视频通道号              */
    sv_video_format_t       format;         /* 输入制式(PAL/NTSC/AHD)  */
    sv_uint16_t             width;          /* 视频显示宽度            */
    sv_uint16_t             height;         /* 视频显示高度            */
    sv_bool_t               enabled;        /* 该通道是否使能          */
} sv_lcd_video_ch_cfg_t;

/**
 * @brief 视频通道配置表
 * @note Server 层运行时缓存，每通道独立配置
 */
typedef struct {
    sv_uint8_t              count;          /* 通道个数 (0/1/2)        */
    sv_lcd_video_ch_cfg_t   channels[SV_LCD_VIDEO_CH_MAX - 1];  /* CH1 + CH2 */
} sv_lcd_video_table_t;

/**
 * @brief 单路LCD通道配置结构体
 */
typedef struct {
    sv_uint8_t              channel;        /* LCD通道号               */
    sv_lcd_config_t         config;         /* LCD屏参                 */
    sv_bool_t               enabled;        /* 该通道是否使能          */
} sv_lcd_ch_cfg_t;

/**
 * @brief LCD通道配置表
 */
typedef struct {
    sv_uint8_t              count;          /* LCD通道个数             */
    sv_lcd_ch_cfg_t         channels[SV_LCD_CH_MAX];  /* LCD通道数组   */
} sv_lcd_table_t;

/**
 * @brief 单路UI通道配置结构体
 */
typedef struct {
    sv_lcd_ui_ch_t          channel;        /* UI通道号               */
    sv_lcd_ui_config_t      config;         /* UI显示参数             */
    sv_bool_t               enabled;        /* 该通道是否使能          */
} sv_lcd_ui_ch_cfg_t;

/**
 * @brief UI通道配置表
 */
typedef struct {
    sv_uint8_t              count;          /* UI通道个数             */
    sv_lcd_ui_ch_cfg_t      channels[SV_LCD_UI_CH_COUNT - 1];  /* UI通道数组 */
} sv_lcd_ui_table_t;

/**
 * @brief 触摸类型枚举
 * @note 用于标识当前板卡触摸芯片类型, 由配置工具下发
 */
typedef enum {
    SV_TOUCH_TYPE_NONE   = 0,   /* 无触摸 */
    SV_TOUCH_TYPE_GT911  = 1,   /* GT911 触摸芯片 */
} sv_touch_type_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* COMMON_LCD_H */
