#ifndef __SV_BSP_COMMON_CFG_H__
#define __SV_BSP_COMMON_CFG_H__

/* ================================1、板载硬件平台选择======================================*/
#define SV_BOARD_PLATFORM_XIANJI     1   /* 先楫 HPM6800 系列 */
#define SV_BOARD_PLATFORM_SICHE      2   /* 思澈 SF32LB 系列 */
#define SV_BOARD_PLATFORM_KAIYANG    3   /* 开阳系列 */
#define SV_BOARD_PLATFORM            SV_BOARD_PLATFORM_SICHE

/* ================================2、平台 SOC/BOARD 宏定义======================================*/
#if SV_BOARD_PLATFORM == SV_BOARD_PLATFORM_XIANJI
    /* 先楫平台: HPM6800 */
    #define SV_BSP_BOARD_HPM6800         1
    #define SV_BSP_SOC_HPM6800           1

#elif SV_BOARD_PLATFORM == SV_BOARD_PLATFORM_SICHE
    /* 思澈平台: SF32LB57X */
    #define SV_BSP_BOARD_57X             1
    #define SV_BSP_SOC_SF32LB57X         1

#elif SV_BOARD_PLATFORM == SV_BOARD_PLATFORM_KAIYANG
    /* 开阳平台 */
    #define SV_BSP_BOARD_KAIYANG         1
    #define SV_BSP_SOC_KAIYANG           1

#else
    #error "SV_BOARD_PLATFORM 未定义或值无效，请在 XIANJI / SICHE / KAIYANG 中选择"
#endif

/* ================================3、核心与 OS 配置======================================*/
#define SV_BSP_CORE_HCPU             1
#define SV_OS_BACKEND_RTTHREAD      1
#define SV_OS_BACKEND_FREERTOS      2
#define SV_OS_BACKEND_BAREMETAL     3
#define SV_OS_BACKEND_THREADX       4
#define SV_BOARD_OS_TYPE            SV_OS_BACKEND_RTTHREAD
/* ================================4、LCD 配置======================================*/
#include "common_lcd.h"   /* 引入 SV_LCD_IF_xxx / SV_LCD_FORMAT_xxx / SV_VIDEO_xxx 等枚举常量 */
#include "hal_i2c.h"      /* 引入 SV_HAL_I2C_CHANNEL_xxx 等 HAL 通道枚举 */

/** @brief 1: use SDK panel driver and pinmux; 0: use application LCD/video setup. */
#ifndef SV_USE_SDK_LCD_CONFIG
#define SV_USE_SDK_LCD_CONFIG       1
#endif

#define SV_LCD_BOARD_TYPE_CFG       SV_LCD_IF_RGB              /* 板载 LCD 类型(取 sv_lcd_interface_t): RGB 屏 */
#define SV_TOUCH_TYPE_CFG           SV_TOUCH_TYPE_GT911        /* 板载触摸: GT911 */
#define SV_BOARD_TOUCH_TYPE         SV_TOUCH_TYPE_GT911        /* sv_gt911.c 实际判断的宏 */
#define SV_USING_TOUCH_OWN          1                          /* 使用自定义 GT911 触摸驱动(不依赖 SDK gt911.c) */

/* 面板分辨率/像素格式/时序等按屏型分派，见下方 #if SV_BOARD_LCD_TYPE 分支 */

#define SV_LCD_UI_WIDTH_CFG         1920                       /* 默认 UI 层宽度(像素) */
#define SV_LCD_UI_HEIGHT_CFG        720                        /* 默认 UI 层高度(像素) */
#define SV_LCD_VIDEO_COUNT_CFG      2                          /* 默认视频输入通道数 */
/* 通道 CH1 默认配置 (PAL) */
#define SV_LCD_VIDEO_CH1_FORMAT_CFG     SV_VIDEO_FORMAT_PAL          /* 通道 CH1 默认视频格式: PAL */
#define SV_LCD_VIDEO_CH1_PIXEL_FMT_CFG SV_VIDEO_PIXEL_FORMAT_YUV422 /* 通道 CH1 默认像素格式: YUV422 */
#define SV_LCD_VIDEO_CH1_DECODER_CFG   SV_VIDEO_DECODER_TP2860      /* 通道 CH1 默认解码器: TP2860 */
#define SV_LCD_VIDEO_CH1_WIDTH_CFG     800                        /* 通道 CH1 默认宽度(像素) */
#define SV_LCD_VIDEO_CH1_HEIGHT_CFG    480                        /* 通道 CH1 默认高度(像素) */
/* 通道 CH2 默认配置 (NTSC) */
#define SV_LCD_VIDEO_CH2_FORMAT_CFG     SV_VIDEO_FORMAT_NTSC        /* 通道 CH2 默认视频格式: NTSC */
#define SV_LCD_VIDEO_CH2_PIXEL_FMT_CFG SV_VIDEO_PIXEL_FORMAT_YUV422 /* 通道 CH2 默认像素格式: YUV422 */
#define SV_LCD_VIDEO_CH2_DECODER_CFG   SV_VIDEO_DECODER_TP2860      /* 通道 CH2 默认解码器: TP2860 */
#define SV_LCD_VIDEO_CH2_WIDTH_CFG     800                        /* 通道 CH2 默认宽度(像素) */
#define SV_LCD_VIDEO_CH2_HEIGHT_CFG    480                        /* 通道 CH2 默认高度(像素) */
/* ---------- 板级视频解码器 I2C 配置 (TP2860) ---------- */
#define SV_LCD_DECODER_RES_PAL_W_CFG    800      /* PAL 分辨率宽 */
#define SV_LCD_DECODER_RES_PAL_H_CFG    480      /* PAL 分辨率高 */
#define SV_LCD_DECODER_RES_NTSC_W_CFG   800      /* NTSC 分辨率宽 */
#define SV_LCD_DECODER_RES_NTSC_H_CFG   480      /* NTSC 分辨率高 */
#define SV_LCD_DECODER_RES_AHD_W_CFG    1280     /* AHD 分辨率宽 */
#define SV_LCD_DECODER_RES_AHD_H_CFG    720      /* AHD 分辨率高 */
#define SV_LCD_DECODER_CH1_ADDR_CFG    0x44      /* 解码器 CH1 I2C 从机地址 */
#define SV_LCD_DECODER_CH2_ADDR_CFG    0x45      /* 解码器 CH2 I2C 从机地址 */
#define SV_LCD_DECODER_I2C_CH1_CFG     SV_HAL_I2C_CHANNEL_0   /* 解码器 CH1 I2C 通道 */
#define SV_LCD_DECODER_I2C_CH2_CFG     SV_HAL_I2C_CHANNEL_1   /* 解码器 CH2 I2C 通道 */
#define SV_LCD_DECODER_I2C_SPEED_CFG   SV_I2C_MODE_NORMAL     /* 解码器 I2C 速度模式 */
#define SV_LCD_DECODER_I2C_ADDR_MODE_CFG SV_I2C_ADDR_7BIT    /* 解码器 I2C 寻址模式 */
#define SV_LCD_DECODER_I2C_TIMEOUT_CFG 100U                   /* 解码器 I2C 超时(ms) */

#define SV_BOARD_LCD_TYPE         1   /* 取值: 1=RGB(对应 SV_LCD_IF_RGB), 2=LVDS, 3=MIPI; 供 #if 预处理分支使用 */
#if SV_BOARD_LCD_TYPE == 1   /* RGB 屏 */
#define SV_LCD_ID              0x8001          /* 驱动 ID */

/* ---------- 面板参数与 DPI 时序 (单一来源, 对齐 SDK htm_h070a20.c A01 1024x600) ---------- */
#define SV_LCD_INTERFACE_CFG        SV_LCD_IF_RGB              /* 默认显示接口类型: RGB */
#define SV_LCD_WIDTH_CFG            LCD_HOR_RES_MAX            /* 默认屏幕宽度(像素) */
#define SV_LCD_HEIGHT_CFG           LCD_VER_RES_MAX            /* 默认屏幕高度(像素) */
#define SV_LCD_FORMAT_CFG           SV_LCD_FORMAT_ARGB8888     /* 默认像素格式: ARGB8888 */
#define SV_LCD_PIXEL_CLOCK_CFG      48000000U                  /* 像素时钟(Hz): 48MHz (SDK H070A20 A01) */
#define SV_LCD_H_ACTIVE_CFG         LCD_HOR_RES_MAX            /* 水平有效像素 */
#define SV_LCD_H_FP_CFG             160                        /* 水平前肩(HFP): 160 DCLK (SDK H070A20 A01) */
#define SV_LCD_H_BP_CFG             136                        /* 水平后肩(HBP): 136 DCLK (SDK H070A20 A01) */
#define SV_LCD_H_SYNC_CFG           24                         /* 水平同步宽度(HSW): 24 DCLK (SDK H070A20 A01) */
#define SV_LCD_V_ACTIVE_CFG         LCD_VER_RES_MAX            /* 垂直有效像素 */
#define SV_LCD_V_FP_CFG             12                         /* 垂直前肩(VFP): 12 H (SDK H070A20 A01) */
#define SV_LCD_V_BP_CFG             21                         /* 垂直后肩(VBP): 21 H (SDK H070A20 A01) */
#define SV_LCD_V_SYNC_CFG           3                          /* 垂直同步宽度(VSW): 3 H (SDK H070A20 A01) */
/* 极性: 1=低有效, 0=高有效 (DPI 组已合并到上方, 极性无对应项故保留) */
#define SV_LCD_PCLK_POLARITY        1               /* PCLK 上升沿采样 */
#define SV_LCD_DE_POLARITY          0               /* DE 极性 */
#define SV_LCD_VS_POLARITY          1               /* VS 极性 */
#define SV_LCD_HS_POLARITY          1               /* HS 极性 */
#elif SV_BOARD_LCD_TYPE == 2   /* LVDS 屏 */

#elif SV_BOARD_LCD_TYPE == 3   /* MIPI 屏 */
/* ========== 面板参数 ========== */
#define SV_MIPI_LCD_ID              0x8002          /* 驱动 ID (区别于 DPI 的 0x8001) */
#define SV_MIPI_IC_PIXEL_WIDTH      (480)           /* IC 最大像素宽度 */
#define SV_MIPI_IC_PIXEL_HEIGHT     (800)           /* IC 最大像素高度 */

/* ========== DSI 接口参数 ========== */
#define SV_MIPI_DSI_FREQ            DSI_FREQ_528Mbps  /* DSI 速率 */
#define SV_MIPI_DSI_LANES           DSI_TWO_DATA_LANES /* 数据通道数 */

/* ========== DSI Video 模式时序参数 ========== */
#define SV_MIPI_VS_WIDTH            4               /* VS 宽度 (行) */
#define SV_MIPI_VBP                 20              /* 垂直后肩 */
#define SV_MIPI_VFP                 20              /* 垂直前肩 */

#define SV_MIPI_HS_WIDTH            12              /* HS 宽度 (PCLK) */
#define SV_MIPI_HBP                 30              /* 水平后肩 */
#define SV_MIPI_HFP                 30              /* 水平前肩 */

/* ========== 初始化命令表最大长度 ========== */
#define SV_MIPI_MAX_CMD_LEN         18
#endif /* SV_BOARD_LCD_TYPE */

/* ======================================================================
 * 4.x、LCD 引脚配置 (由 sv_bsp_lcd_cfg.c 引用)
 * ====================================================================== */
/* ---------- LCD DPI RGB 接口引脚 ----------
 * 对标 SDK customer/boards/sf32lb57-lcd_n16r8_dpi：
 * R[7:0] = PA24~PA31
 * G[7:0] = PA32/PA33/PA37~PA42
 * B[7:0] = PA43/PA44/PA45/PA52/PA53/PA54/PA46/PA47
 * CLK/HSYNC/VSYNC/DE = PA48/PA49/PA51/PA50
 */
/* 控制信号 */
#define SV_LCD_RGB_CLK_PIN_CFG        48                       /* PCLK  : PA48 */
#define SV_LCD_RGB_CLK_FUNC_CFG       SV_GPIO_AF_RGB0_CLK
#define SV_LCD_RGB_EN_PIN_CFG         50                       /* DE    : PA50 */
#define SV_LCD_RGB_EN_FUNC_CFG        SV_GPIO_AF_RGB0_EN
#define SV_LCD_RGB_HSYNC_PIN_CFG      49                       /* HSYNC : PA49 */
#define SV_LCD_RGB_HSYNC_FUNC_CFG     SV_GPIO_AF_RGB0_HSYNC
#define SV_LCD_RGB_VSYNC_PIN_CFG      51                       /* VSYNC : PA51 */
#define SV_LCD_RGB_VSYNC_FUNC_CFG     SV_GPIO_AF_RGB0_VSYNC
/* R[7:0] */
#define SV_LCD_RGB_R0_PIN_CFG         24                       /* PA24 */
#define SV_LCD_RGB_R0_FUNC_CFG        SV_GPIO_AF_RGB0_R_0
#define SV_LCD_RGB_R1_PIN_CFG         25                       /* PA25 */
#define SV_LCD_RGB_R1_FUNC_CFG        SV_GPIO_AF_RGB0_R_1
#define SV_LCD_RGB_R2_PIN_CFG         26                       /* PA26 */
#define SV_LCD_RGB_R2_FUNC_CFG        SV_GPIO_AF_RGB0_R_2
#define SV_LCD_RGB_R3_PIN_CFG         27                       /* PA27 */
#define SV_LCD_RGB_R3_FUNC_CFG        SV_GPIO_AF_RGB0_R_3
#define SV_LCD_RGB_R4_PIN_CFG         28                       /* PA28 */
#define SV_LCD_RGB_R4_FUNC_CFG        SV_GPIO_AF_RGB0_R_4
#define SV_LCD_RGB_R5_PIN_CFG         29                       /* PA29 */
#define SV_LCD_RGB_R5_FUNC_CFG        SV_GPIO_AF_RGB0_R_5
#define SV_LCD_RGB_R6_PIN_CFG         30                       /* PA30 */
#define SV_LCD_RGB_R6_FUNC_CFG        SV_GPIO_AF_RGB0_R_6
#define SV_LCD_RGB_R7_PIN_CFG         31                       /* PA31 */
#define SV_LCD_RGB_R7_FUNC_CFG        SV_GPIO_AF_RGB0_R_7
/* G[7:0] */
#define SV_LCD_RGB_G0_PIN_CFG         32                       /* PA32 */
#define SV_LCD_RGB_G0_FUNC_CFG        SV_GPIO_AF_RGB0_G_0
#define SV_LCD_RGB_G1_PIN_CFG         33                       /* PA33 */
#define SV_LCD_RGB_G1_FUNC_CFG        SV_GPIO_AF_RGB0_G_1
#define SV_LCD_RGB_G2_PIN_CFG         37                       /* PA37 */
#define SV_LCD_RGB_G2_FUNC_CFG        SV_GPIO_AF_RGB0_G_2
#define SV_LCD_RGB_G3_PIN_CFG         38                       /* PA38 */
#define SV_LCD_RGB_G3_FUNC_CFG        SV_GPIO_AF_RGB0_G_3
#define SV_LCD_RGB_G4_PIN_CFG         39                       /* PA39 */
#define SV_LCD_RGB_G4_FUNC_CFG        SV_GPIO_AF_RGB0_G_4
#define SV_LCD_RGB_G5_PIN_CFG         40                       /* PA40 */
#define SV_LCD_RGB_G5_FUNC_CFG        SV_GPIO_AF_RGB0_G_5
#define SV_LCD_RGB_G6_PIN_CFG         41                       /* PA41 */
#define SV_LCD_RGB_G6_FUNC_CFG        SV_GPIO_AF_RGB0_G_6
#define SV_LCD_RGB_G7_PIN_CFG         42                       /* PA42 */
#define SV_LCD_RGB_G7_FUNC_CFG        SV_GPIO_AF_RGB0_G_7
/* B[7:0] */
#define SV_LCD_RGB_B0_PIN_CFG         43                       /* PA43 */
#define SV_LCD_RGB_B0_FUNC_CFG        SV_GPIO_AF_RGB0_B_0
#define SV_LCD_RGB_B1_PIN_CFG         44                       /* PA44 */
#define SV_LCD_RGB_B1_FUNC_CFG        SV_GPIO_AF_RGB0_B_1
#define SV_LCD_RGB_B2_PIN_CFG         45                       /* PA45 */
#define SV_LCD_RGB_B2_FUNC_CFG        SV_GPIO_AF_RGB0_B_2
#define SV_LCD_RGB_B3_PIN_CFG         52                       /* PA52 */
#define SV_LCD_RGB_B3_FUNC_CFG        SV_GPIO_AF_RGB0_B_3
#define SV_LCD_RGB_B4_PIN_CFG         53                       /* PA53 */
#define SV_LCD_RGB_B4_FUNC_CFG        SV_GPIO_AF_RGB0_B_4
#define SV_LCD_RGB_B5_PIN_CFG         54                       /* PA54 */
#define SV_LCD_RGB_B5_FUNC_CFG        SV_GPIO_AF_RGB0_B_5
#define SV_LCD_RGB_B6_PIN_CFG         46                       /* PA46 */
#define SV_LCD_RGB_B6_FUNC_CFG        SV_GPIO_AF_RGB0_B_6
#define SV_LCD_RGB_B7_PIN_CFG         47                       /* PA47 */
#define SV_LCD_RGB_B7_FUNC_CFG        SV_GPIO_AF_RGB0_B_7
/* RGB 接口引脚统一上下拉: 无上下拉 */
#define SV_LCD_RGB_PULL_CFG           SV_GPIO_PULL_NONE

/* ---------- MIPI/LVDS 背光控制引脚 (待板级原理图确定, 暂占位) ---------- */
#define SV_LCD_MIPI_BL_EN_PIN_CFG     0                        /* FIXME: BL_EN 引脚号 */
#define SV_LCD_MIPI_BL_EN_FUNC_CFG    SV_GPIO_AF_GPIO           /* BL_EN 复用功能 */
#define SV_LCD_MIPI_BL_PWM_PIN_CFG    0                        /* FIXME: BL_PWM 引脚号 */
#define SV_LCD_MIPI_BL_PWM_FUNC_CFG   SV_GPIO_AF_GPTMR0_COMP_0  /* BL_PWM 复用功能 */
#define SV_LCD_LVDS_BL_EN_PIN_CFG     0                        /* FIXME: BL_EN 引脚号 */
#define SV_LCD_LVDS_BL_EN_FUNC_CFG    SV_GPIO_AF_GPIO           /* BL_EN 复用功能 */
#define SV_LCD_LVDS_BL_PWM_PIN_CFG    0                        /* FIXME: BL_PWM 引脚号 */
#define SV_LCD_LVDS_BL_PWM_FUNC_CFG   SV_GPIO_AF_GPTMR0_COMP_0  /* BL_PWM 复用功能 */
/* 背光引脚统一上下拉: 无上下拉 */
#define SV_LCD_BL_PULL_CFG            SV_GPIO_PULL_NONE

/* ---------- 视频通道0 (CH1) 引脚: I2C0 解码器通信 + CAM0 BT656 视频数据 (待板级原理图确定, 暂占位) ---------- */
#define SV_LCD_VIDEO0_I2C_SCL_PIN_CFG    0                     /* FIXME: I2C0 SCL 引脚号 */
#define SV_LCD_VIDEO0_I2C_SCL_FUNC_CFG   SV_GPIO_AF_I2C0_SCL
#define SV_LCD_VIDEO0_I2C_SDA_PIN_CFG    0                     /* FIXME: I2C0 SDA 引脚号 */
#define SV_LCD_VIDEO0_I2C_SDA_FUNC_CFG   SV_GPIO_AF_I2C0_SDA
#define SV_LCD_VIDEO0_CAM_PIXCLK_PIN_CFG 0                    /* FIXME: CAM0 PIXCLK 引脚号 */
#define SV_LCD_VIDEO0_CAM_PIXCLK_FUNC_CFG SV_GPIO_AF_CAM0_PIXCLK
#define SV_LCD_VIDEO0_CAM_HSYNC_PIN_CFG  0                    /* FIXME: CAM0 HSYNC 引脚号 */
#define SV_LCD_VIDEO0_CAM_HSYNC_FUNC_CFG SV_GPIO_AF_CAM0_HSYNC
#define SV_LCD_VIDEO0_CAM_VSYNC_PIN_CFG  0                    /* FIXME: CAM0 VSYNC 引脚号 */
#define SV_LCD_VIDEO0_CAM_VSYNC_FUNC_CFG SV_GPIO_AF_CAM0_VSYNC
#define SV_LCD_VIDEO0_CAM_D2_PIN_CFG     0                    /* FIXME: CAM0 D2 引脚号 */
#define SV_LCD_VIDEO0_CAM_D2_FUNC_CFG    SV_GPIO_AF_CAM0_D_2
#define SV_LCD_VIDEO0_CAM_D3_PIN_CFG     0
#define SV_LCD_VIDEO0_CAM_D3_FUNC_CFG    SV_GPIO_AF_CAM0_D_3
#define SV_LCD_VIDEO0_CAM_D4_PIN_CFG     0
#define SV_LCD_VIDEO0_CAM_D4_FUNC_CFG    SV_GPIO_AF_CAM0_D_4
#define SV_LCD_VIDEO0_CAM_D5_PIN_CFG     0
#define SV_LCD_VIDEO0_CAM_D5_FUNC_CFG    SV_GPIO_AF_CAM0_D_5
#define SV_LCD_VIDEO0_CAM_D6_PIN_CFG     0
#define SV_LCD_VIDEO0_CAM_D6_FUNC_CFG    SV_GPIO_AF_CAM0_D_6
#define SV_LCD_VIDEO0_CAM_D7_PIN_CFG     0
#define SV_LCD_VIDEO0_CAM_D7_FUNC_CFG    SV_GPIO_AF_CAM0_D_7
#define SV_LCD_VIDEO0_CAM_D8_PIN_CFG     0
#define SV_LCD_VIDEO0_CAM_D8_FUNC_CFG    SV_GPIO_AF_CAM0_D_8
#define SV_LCD_VIDEO0_CAM_D9_PIN_CFG     0
#define SV_LCD_VIDEO0_CAM_D9_FUNC_CFG    SV_GPIO_AF_CAM0_D_9

/* ---------- 视频通道1 (CH2) 引脚: I2C1 解码器通信 + CAM1 BT656 视频数据 (待板级原理图确定, 暂占位) ---------- */
#define SV_LCD_VIDEO1_I2C_SCL_PIN_CFG    0                     /* FIXME: I2C1 SCL 引脚号 */
#define SV_LCD_VIDEO1_I2C_SCL_FUNC_CFG   SV_GPIO_AF_I2C1_SCL
#define SV_LCD_VIDEO1_I2C_SDA_PIN_CFG    0                     /* FIXME: I2C1 SDA 引脚号 */
#define SV_LCD_VIDEO1_I2C_SDA_FUNC_CFG   SV_GPIO_AF_I2C1_SDA
#define SV_LCD_VIDEO1_CAM_PIXCLK_PIN_CFG 0                    /* FIXME: CAM1 PIXCLK 引脚号 */
#define SV_LCD_VIDEO1_CAM_PIXCLK_FUNC_CFG SV_GPIO_AF_CAM0_PIXCLK  /* FIXME: 复用功能待确认(CAM1) */
#define SV_LCD_VIDEO1_CAM_HSYNC_PIN_CFG  0                    /* FIXME: CAM1 HSYNC 引脚号 */
#define SV_LCD_VIDEO1_CAM_HSYNC_FUNC_CFG SV_GPIO_AF_CAM0_HSYNC  /* FIXME: 复用功能待确认(CAM1) */
#define SV_LCD_VIDEO1_CAM_VSYNC_PIN_CFG  0                    /* FIXME: CAM1 VSYNC 引脚号 */
#define SV_LCD_VIDEO1_CAM_VSYNC_FUNC_CFG SV_GPIO_AF_CAM0_VSYNC  /* FIXME: 复用功能待确认(CAM1) */
#define SV_LCD_VIDEO1_CAM_D2_PIN_CFG     0                    /* FIXME: CAM1 D2 引脚号 */
#define SV_LCD_VIDEO1_CAM_D2_FUNC_CFG    SV_GPIO_AF_CAM0_D_2     /* FIXME: 复用功能待确认(CAM1) */
#define SV_LCD_VIDEO1_CAM_D3_PIN_CFG     0
#define SV_LCD_VIDEO1_CAM_D3_FUNC_CFG    SV_GPIO_AF_CAM0_D_3
#define SV_LCD_VIDEO1_CAM_D4_PIN_CFG     0
#define SV_LCD_VIDEO1_CAM_D4_FUNC_CFG    SV_GPIO_AF_CAM0_D_4
#define SV_LCD_VIDEO1_CAM_D5_PIN_CFG     0
#define SV_LCD_VIDEO1_CAM_D5_FUNC_CFG    SV_GPIO_AF_CAM0_D_5
#define SV_LCD_VIDEO1_CAM_D6_PIN_CFG     0
#define SV_LCD_VIDEO1_CAM_D6_FUNC_CFG    SV_GPIO_AF_CAM0_D_6
#define SV_LCD_VIDEO1_CAM_D7_PIN_CFG     0
#define SV_LCD_VIDEO1_CAM_D7_FUNC_CFG    SV_GPIO_AF_CAM0_D_7
#define SV_LCD_VIDEO1_CAM_D8_PIN_CFG     0
#define SV_LCD_VIDEO1_CAM_D8_FUNC_CFG    SV_GPIO_AF_CAM0_D_8
#define SV_LCD_VIDEO1_CAM_D9_PIN_CFG     0
#define SV_LCD_VIDEO1_CAM_D9_FUNC_CFG    SV_GPIO_AF_CAM0_D_9

/* 视频通道引脚统一上下拉: 解码器 I2C 上拉, 视频数据 无上下拉 */
#define SV_LCD_VIDEO_I2C_PULL_CFG     SV_GPIO_PULL_UP
#define SV_LCD_VIDEO_CAM_PULL_CFG     SV_GPIO_PULL_NONE

/* ================================6、ADC 配置======================================*/
#include "sever_common_adc.h"   /* 引入 SV_ADC_GROUPx / SV_ADC_MODE_xxx 等枚举常量 */

/* ---------- ADC 逻辑通道0 板级硬件参数（CH1 类比替换 gpio/phy 即可） ---------- */
#define SV_ADC_CH0_GPIO_PIN_CFG        134                     /* ADC0 复用 GPIO 引脚号(PB_38) */
#define SV_ADC_CH0_PHYSICAL_CH_CFG     6                       /* 统一物理通道号: GPADC_CH6 */
#define SV_ADC_CH0_GROUP_CFG           SV_ADC_GROUP0           /* ADC 组: GROUP0 */
#define SV_ADC_CH0_MODE_CFG            SV_ADC_MODE_SEQUENCE    /* 转换模式: 多通道顺序转换 */
#define SV_ADC_CH0_CLK_DIV_CFG         SV_ADC_CLOCK_DRIVER_4   /* ADC 时钟分频: 4 分频 */
#define SV_ADC_CH0_TRIGGER_SRC_CFG     SV_ADC_TRIGGER_SOFTWARE /* 触发源: 软件触发 */
#define SV_ADC_CH0_SAMPLE_TIME_CFG     30U                        /* 采样时间: 固定 30 个 ADC 时钟周期 */
#define SV_ADC_CH0_SAMPLE_CYCLES_CFG   30                      /* 自定义采样周期(单位: ADC 时钟周期) */

/* ---------- ADC 逻辑通道1 板级硬件参数 ---------- */
#define SV_ADC_CH1_GPIO_PIN_CFG        130                     /* ADC1 复用 GPIO 引脚号(PB_34) */
#define SV_ADC_CH1_PHYSICAL_CH_CFG     2                       /* 统一物理通道号: GPADC_CH2 */
#define SV_ADC_CH1_GROUP_CFG           SV_ADC_GROUP0           /* ADC 组: GROUP0 */
#define SV_ADC_CH1_MODE_CFG            SV_ADC_MODE_SEQUENCE    /* 转换模式: 多通道顺序转换 */
#define SV_ADC_CH1_CLK_DIV_CFG         SV_ADC_CLOCK_DRIVER_4   /* ADC 时钟分频: 4 分频 */
#define SV_ADC_CH1_TRIGGER_SRC_CFG     SV_ADC_TRIGGER_SOFTWARE /* 触发源: 软件触发 */
#define SV_ADC_CH1_SAMPLE_TIME_CFG     30U                        /* 采样时间: 固定 30 个 ADC 时钟周期 */
#define SV_ADC_CH1_SAMPLE_CYCLES_CFG   30                      /* 自定义采样周期(单位: ADC 时钟周期) */

/* ---------- ADC 默认分辨率配置（每通道独立宏，下标与通道号一致） ---------- */
#define SV_ADC_CH0_RESOLUTION_CFG      SV_ADC_RESOLUTION_12BIT /* 通道 CH0 默认 12 位分辨率 */
#define SV_ADC_CH1_RESOLUTION_CFG      SV_ADC_RESOLUTION_12BIT /* 通道 CH1 默认 12 位分辨率 */
#define SV_ADC_CH2_RESOLUTION_CFG      SV_ADC_RESOLUTION_12BIT /* 通道 CH2 默认 12 位分辨率 */
#define SV_ADC_CH3_RESOLUTION_CFG      SV_ADC_RESOLUTION_12BIT /* 通道 CH3 默认 12 位分辨率 */
#define SV_ADC_CH4_RESOLUTION_CFG      SV_ADC_RESOLUTION_16BIT /* 通道 CH4 默认 16 位分辨率 */
#define SV_ADC_CH5_RESOLUTION_CFG      SV_ADC_RESOLUTION_16BIT /* 通道 CH5 默认 16 位分辨率 */
#define SV_ADC_CH6_RESOLUTION_CFG      SV_ADC_RESOLUTION_16BIT /* 通道 CH6 默认 16 位分辨率 */
#define SV_ADC_CH7_RESOLUTION_CFG      SV_ADC_RESOLUTION_16BIT /* 通道 CH7 默认 16 位分辨率 */
#define SV_ADC_CH8_RESOLUTION_CFG      SV_ADC_RESOLUTION_16BIT /* 通道 CH8 默认 16 位分辨率 */
#define SV_ADC_CH9_RESOLUTION_CFG      SV_ADC_RESOLUTION_16BIT /* 通道 CH9 默认 16 位分辨率 */
#define SV_ADC_CH10_RESOLUTION_CFG     SV_ADC_RESOLUTION_16BIT /* 通道 CH10 默认 16 位分辨率 */
#define SV_ADC_CH11_RESOLUTION_CFG     SV_ADC_RESOLUTION_16BIT /* 通道 CH11 默认 16 位分辨率 */
#define SV_ADC_CH12_RESOLUTION_CFG     SV_ADC_RESOLUTION_16BIT /* 通道 CH12 默认 16 位分辨率 */
#define SV_ADC_CH13_RESOLUTION_CFG     SV_ADC_RESOLUTION_16BIT /* 通道 CH13 默认 16 位分辨率 */
#define SV_ADC_CH14_RESOLUTION_CFG     SV_ADC_RESOLUTION_16BIT /* 通道 CH14 默认 16 位分辨率 */
#define SV_ADC_CH15_RESOLUTION_CFG     SV_ADC_RESOLUTION_16BIT /* 通道 CH15 默认 16 位分辨率 */

/* ================================7、UART 配置======================================*/
#include "common_uart.h"   /* 引入 SV_UART_DATA_BITS_xxx / SV_UART_PARITY_xxx 等枚举常量 */
#include "common_gpio.h"   /* 引入 SV_GPIO_AF_UARTx_TXD/RXD 等引脚复用枚举常量 */

/* ---------- UART 逻辑通道0 板级硬件参数（当前仅 CH0 在映射表中定义） ---------- */
#define SV_UART_CH0_PHYSICAL_CH_CFG    6                       /* 物理通道号: UART6 */
#define SV_UART_CH0_TX_PIN_CFG         97                      /* TX 引脚号: PB01 */
#define SV_UART_CH0_TX_FUNC_CFG        SV_GPIO_AF_UART6_TXD    /* TX 引脚复用功能 */
#define SV_UART_CH0_RX_PIN_CFG         96                      /* RX 引脚号: PB00 */
#define SV_UART_CH0_RX_FUNC_CFG        SV_GPIO_AF_UART6_RXD    /* RX 引脚复用功能 */
#define SV_UART_CH0_FIFO_EN_CFG        SV_TRUE                 /* FIFO 使能: 开启 */
#define SV_UART_CH0_DMA_EN_CFG         SV_TRUE                 /* DMA 使能: 开启 */
#define SV_UART_CH0_TX_FIFO_LEVEL_CFG  0                       /* TX FIFO 触发水线(0~阈值) */
#define SV_UART_CH0_RX_FIFO_LEVEL_CFG  0                       /* RX FIFO 触发水线(0~阈值) */

/* ---------- UART 默认通信参数配置（每通道独立，下标与通道号一致） ---------- */
/* 通道 CH0 */
#define SV_UART_CH0_BAUDRATE_CFG       (115200)                /* 通道 CH0 默认波特率 */
#define SV_UART_CH0_DATA_BITS_CFG      SV_UART_DATA_BITS_8     /* 通道 CH0 默认数据位: 8 位 */
#define SV_UART_CH0_STOP_BITS_CFG      SV_UART_STOP_BITS_1     /* 通道 CH0 默认停止位: 1 位 */
#define SV_UART_CH0_PARITY_CFG         SV_UART_PARITY_NONE     /* 通道 CH0 默认校验位: 无校验 */
#define SV_UART_CH0_FLOW_CONTROL_CFG   SV_UART_FLOW_CONTROL_NONE /* 通道 CH0 默认流控: 无流控 */
/* 通道 CH1 */
#define SV_UART_CH1_BAUDRATE_CFG       (115200)                /* 通道 CH1 默认波特率 */
#define SV_UART_CH1_DATA_BITS_CFG      SV_UART_DATA_BITS_8     /* 通道 CH1 默认数据位: 8 位 */
#define SV_UART_CH1_STOP_BITS_CFG      SV_UART_STOP_BITS_1     /* 通道 CH1 默认停止位: 1 位 */
#define SV_UART_CH1_PARITY_CFG         SV_UART_PARITY_NONE     /* 通道 CH1 默认校验位: 无校验 */
#define SV_UART_CH1_FLOW_CONTROL_CFG   SV_UART_FLOW_CONTROL_NONE /* 通道 CH1 默认流控: 无流控 */
/* 通道 CH2 */
#define SV_UART_CH2_BAUDRATE_CFG       (115200)                /* 通道 CH2 默认波特率 */
#define SV_UART_CH2_DATA_BITS_CFG      SV_UART_DATA_BITS_8     /* 通道 CH2 默认数据位: 8 位 */
#define SV_UART_CH2_STOP_BITS_CFG      SV_UART_STOP_BITS_1     /* 通道 CH2 默认停止位: 1 位 */
#define SV_UART_CH2_PARITY_CFG         SV_UART_PARITY_NONE     /* 通道 CH2 默认校验位: 无校验 */
#define SV_UART_CH2_FLOW_CONTROL_CFG   SV_UART_FLOW_CONTROL_NONE /* 通道 CH2 默认流控: 无流控 */

/* ================================8、CAN 配置======================================*/
#include "sever_common_can.h"    /* 引入 SV_CAN_MODE_NORMAL 等枚举常量 */
#include "common_gpio.h"   /* 引入 SV_GPIO_AF_MCANx_TXD/RXD 等引脚复用枚举常量 */

/* ---------- CAN 逻辑通道0 板级硬件参数 ---------- */
#define SV_CAN_CH0_PHYSICAL_CH_CFG     0                       /* 物理通道号: MCAN1 */
#define SV_CAN_CH0_TX_PIN_CFG          0                       /* TX 引脚号: PA00 */
#define SV_CAN_CH0_TX_FUNC_CFG         SV_GPIO_AF_MCAN1_TXD    /* TX 引脚复用功能 */
#define SV_CAN_CH0_RX_PIN_CFG          3                       /* RX 引脚号: PA03 */
#define SV_CAN_CH0_RX_FUNC_CFG         SV_GPIO_AF_MCAN1_RXD    /* RX 引脚复用功能 */
#define SV_CAN_CH0_STBY_PIN_CFG        0                       /* STBY 引脚号: 无(0) */
#define SV_CAN_CH0_STBY_FUNC_CFG       SV_GPIO_AF_GPIO         /* STBY 引脚复用功能(无) */

/* ---------- CAN 逻辑通道1 板级硬件参数 ---------- */
#define SV_CAN_CH1_PHYSICAL_CH_CFG     1                       /* 物理通道号: MCAN2 */
#define SV_CAN_CH1_TX_PIN_CFG          11                      /* TX 引脚号: PA11 */
#define SV_CAN_CH1_TX_FUNC_CFG         SV_GPIO_AF_MCAN2_TXD    /* TX 引脚复用功能 */
#define SV_CAN_CH1_RX_PIN_CFG          2                       /* RX 引脚号: PA02 */
#define SV_CAN_CH1_RX_FUNC_CFG         SV_GPIO_AF_MCAN2_RXD    /* RX 引脚复用功能 */
#define SV_CAN_CH1_STBY_PIN_CFG        0                       /* STBY 引脚号: 无(0) */
#define SV_CAN_CH1_STBY_FUNC_CFG       SV_GPIO_AF_GPIO         /* STBY 引脚复用功能(无) */

/* ---------- CAN 默认通信参数配置（每通道独立，下标与通道号一致） ---------- */
/* 通道 CH0 */
#define SV_CAN_CH0_BAUDRATE_CFG        (500000)                /* 通道 CH0 默认波特率: 500Kbps */
#define SV_CAN_CH0_CANFD_EN_CFG        SV_FALSE                /* 通道 CH0 默认 CANFD 使能: 关闭 */
#define SV_CAN_CH0_MODE_CFG            SV_CAN_MODE_NORMAL      /* 通道 CH0 默认工作模式: 正常模式 */
/* 通道 CH1 */
#define SV_CAN_CH1_BAUDRATE_CFG        (500000)                /* 通道 CH1 默认波特率: 500Kbps */
#define SV_CAN_CH1_CANFD_EN_CFG        SV_FALSE                /* 通道 CH1 默认 CANFD 使能: 关闭 */
#define SV_CAN_CH1_MODE_CFG            SV_CAN_MODE_NORMAL      /* 通道 CH1 默认工作模式: 正常模式 */

/* ================================9、IO 输入配置======================================*/

/* ---------- IO 输入板级硬件参数（物理IO资源池，每个引脚一个物理GPIO号） ---------- */
/* 物理GPIO号换算: GPIOA=0~95, GPIOB=96~155 (即 PB_N = N + 96) */
#define SV_IO_IN_PIN0_GPIO_PIN_CFG     125     /* IO输入引脚0 物理GPIO号(PB_29) */
#define SV_IO_IN_PIN1_GPIO_PIN_CFG     28      /* IO输入引脚1 物理GPIO号(PA_28) */
#define SV_IO_IN_PIN2_GPIO_PIN_CFG     103     /* IO输入引脚2 物理GPIO号(PB_07) */
/* 注: 引脚4~7 已按按键原理图确认 (SK_UP/SK_DOWN/SK_OK/SK_RID), 见各宏行尾注释 */
#define SV_IO_IN_PIN3_GPIO_PIN_CFG     153     /* IO输入引脚3 物理GPIO号(PB_57): WIFI_WAKE_HOST, WiFi模组专用 */
#define SV_IO_IN_PIN4_GPIO_PIN_CFG     92      /* IO输入引脚4 物理GPIO号(PA_92): SK_UP_CHECK 按键输入 */
#define SV_IO_IN_PIN5_GPIO_PIN_CFG     90      /* IO输入引脚5 物理GPIO号(PA_90): SK_DOWN_CHECK 按键输入 */
#define SV_IO_IN_PIN6_GPIO_PIN_CFG     88      /* IO输入引脚6 物理GPIO号(PA_88): SK_OK_CHECK 按键输入 */
#define SV_IO_IN_PIN7_GPIO_PIN_CFG     86      /* IO输入引脚7 物理GPIO号(PA_86): SK_RID_CHECK 按键输入 */

/* ================================10、IO 输出配置======================================*/

/* ---------- IO 输出板级硬件参数（引脚 ID: PIN0 ~ PIN7） ---------- */
#define SV_IO_OUT_PIN0_GPIO_PIN_CFG    124                     /* IO输出引脚0 物理GPIO号(PB_28) */
#define SV_IO_OUT_PIN0_PULL_CFG        SV_GPIO_PULL_NONE       /* IO输出引脚0 上下拉: 无 */
#define SV_IO_OUT_PIN0_INIT_LEVEL_CFG  SV_GPIO_LEVEL_HIGH      /* IO输出引脚0 初始电平: 高 */
#define SV_IO_OUT_PIN0_OUT_TYPE_CFG    SV_GPIO_OUT_TYPE_PP     /* IO输出引脚0 输出类型: 推挽 */

/* 注: 引脚6~7 的物理GPIO号尚未按硬件原理图确认, 暂以 0 占位; 上下拉/初始电平/输出类型
 *     暂取(无上下拉, 低电平, 推挽), 需按实际器件确认(避免上电误驱动外部电路);
 *     确认前请勿调用对应通道的 sv_bsp_io_out_channel_init(), 否则会配置到错误引脚;
 *     引脚4/5 为 WiFi 模组专用控制脚, 运行期由 sv_bsp_wifi 直接配置与驱动,
 *     严禁再通过 IO 输出通道接口重复初始化, 避免同一引脚被两个所有者改写 */
#define SV_IO_OUT_PIN1_GPIO_PIN_CFG    106                     /* IO输出引脚1 物理GPIO号: PB10 (LCD_STBYB) */
#define SV_IO_OUT_PIN1_PULL_CFG        SV_GPIO_PULL_NONE       /* IO输出引脚1 上下拉: 无(待确认) */
#define SV_IO_OUT_PIN1_INIT_LEVEL_CFG  SV_GPIO_LEVEL_LOW       /* IO输出引脚1 初始电平: 低(待确认) */
#define SV_IO_OUT_PIN1_OUT_TYPE_CFG    SV_GPIO_OUT_TYPE_PP     /* IO输出引脚1 输出类型: 推挽(待确认) */

#define SV_IO_OUT_PIN2_GPIO_PIN_CFG    105                     /* IO输出引脚2 物理GPIO号: PB09 (LCD_BL_EN) */
#define SV_IO_OUT_PIN2_PULL_CFG        SV_GPIO_PULL_NONE       /* IO输出引脚2 上下拉: 无(待确认) */
#define SV_IO_OUT_PIN2_INIT_LEVEL_CFG  SV_GPIO_LEVEL_LOW       /* IO输出引脚2 初始电平: 低(待确认) */
#define SV_IO_OUT_PIN2_OUT_TYPE_CFG    SV_GPIO_OUT_TYPE_PP     /* IO输出引脚2 输出类型: 推挽(待确认) */

#define SV_IO_OUT_PIN3_GPIO_PIN_CFG    104                     /* IO输出引脚3 物理GPIO号: PB08 (LCD_RESET) */
#define SV_IO_OUT_PIN3_PULL_CFG        SV_GPIO_PULL_NONE       /* IO输出引脚3 上下拉: 无(待确认) */
#define SV_IO_OUT_PIN3_INIT_LEVEL_CFG  SV_GPIO_LEVEL_LOW       /* IO输出引脚3 初始电平: 低(待确认) */
#define SV_IO_OUT_PIN3_OUT_TYPE_CFG    SV_GPIO_OUT_TYPE_PP     /* IO输出引脚3 输出类型: 推挽(待确认) */

#define SV_IO_OUT_PIN4_GPIO_PIN_CFG    154                     /* IO输出引脚4 物理GPIO号: PB58 (WIFI/BT_EN, WiFi模组专用) */
#define SV_IO_OUT_PIN4_PULL_CFG        SV_GPIO_PULL_NONE       /* IO输出引脚4 上下拉: 无 */
#define SV_IO_OUT_PIN4_INIT_LEVEL_CFG  SV_GPIO_LEVEL_LOW       /* IO输出引脚4 初始电平: 低(上电不使能模组, 由WiFi BSP按需拉高) */
#define SV_IO_OUT_PIN4_OUT_TYPE_CFG    SV_GPIO_OUT_TYPE_PP     /* IO输出引脚4 输出类型: 推挽 */

#define SV_IO_OUT_PIN5_GPIO_PIN_CFG    155                     /* IO输出引脚5 物理GPIO号: PB59 (MCU_WAKE_BT, WiFi模组专用) */
#define SV_IO_OUT_PIN5_PULL_CFG        SV_GPIO_PULL_NONE       /* IO输出引脚5 上下拉: 无 */
#define SV_IO_OUT_PIN5_INIT_LEVEL_CFG  SV_GPIO_LEVEL_LOW       /* IO输出引脚5 初始电平: 低(无唤醒请求) */
#define SV_IO_OUT_PIN5_OUT_TYPE_CFG    SV_GPIO_OUT_TYPE_PP     /* IO输出引脚5 输出类型: 推挽 */

#define SV_IO_OUT_PIN6_GPIO_PIN_CFG    0                       /* IO输出引脚6 物理GPIO号: 待按原理图填写 */
#define SV_IO_OUT_PIN6_PULL_CFG        SV_GPIO_PULL_NONE       /* IO输出引脚6 上下拉: 无(待确认) */
#define SV_IO_OUT_PIN6_INIT_LEVEL_CFG  SV_GPIO_LEVEL_LOW       /* IO输出引脚6 初始电平: 低(待确认) */
#define SV_IO_OUT_PIN6_OUT_TYPE_CFG    SV_GPIO_OUT_TYPE_PP     /* IO输出引脚6 输出类型: 推挽(待确认) */

#define SV_IO_OUT_PIN7_GPIO_PIN_CFG    0                       /* IO输出引脚7 物理GPIO号: 待按原理图填写 */
#define SV_IO_OUT_PIN7_PULL_CFG        SV_GPIO_PULL_NONE       /* IO输出引脚7 上下拉: 无(待确认) */
#define SV_IO_OUT_PIN7_INIT_LEVEL_CFG  SV_GPIO_LEVEL_LOW       /* IO输出引脚7 初始电平: 低(待确认) */
#define SV_IO_OUT_PIN7_OUT_TYPE_CFG    SV_GPIO_OUT_TYPE_PP     /* IO输出引脚7 输出类型: 推挽(待确认) */

/* ---------- 系统电源控制脚 (引脚8~11, 由 app_io_out.c 初始化) ---------- */
/* 注: 默认电平已按需求确认: 四路均上电即输出高(使能); 修改前需同步核对电源时序 */
#define SV_IO_OUT_PIN8_GPIO_PIN_CFG    91                      /* IO输出引脚8 物理GPIO号: PA91 (PWR_CTR, 5V主电源使能/关闭延时) */
#define SV_IO_OUT_PIN8_PULL_CFG        SV_GPIO_PULL_NONE       /* IO输出引脚8 上下拉: 无 */
#define SV_IO_OUT_PIN8_INIT_LEVEL_CFG  SV_GPIO_LEVEL_HIGH      /* IO输出引脚8 初始电平: 高(上电即保持主电源使能) */
#define SV_IO_OUT_PIN8_OUT_TYPE_CFG    SV_GPIO_OUT_TYPE_PP     /* IO输出引脚8 输出类型: 推挽 */

#define SV_IO_OUT_PIN9_GPIO_PIN_CFG    147                     /* IO输出引脚9 物理GPIO号: PB51 (VCC_3V3_EN, 3.3V电源使能) */
#define SV_IO_OUT_PIN9_PULL_CFG        SV_GPIO_PULL_NONE       /* IO输出引脚9 上下拉: 无 */
#define SV_IO_OUT_PIN9_INIT_LEVEL_CFG  SV_GPIO_LEVEL_HIGH      /* IO输出引脚9 初始电平: 高(上电即使能3.3V) */
#define SV_IO_OUT_PIN9_OUT_TYPE_CFG    SV_GPIO_OUT_TYPE_PP     /* IO输出引脚9 输出类型: 推挽 */

#define SV_IO_OUT_PIN10_GPIO_PIN_CFG   148                     /* IO输出引脚10 物理GPIO号: PB52 (VCC_1V2_EN, 1.2V电源使能) */
#define SV_IO_OUT_PIN10_PULL_CFG       SV_GPIO_PULL_NONE       /* IO输出引脚10 上下拉: 无 */
#define SV_IO_OUT_PIN10_INIT_LEVEL_CFG SV_GPIO_LEVEL_HIGH      /* IO输出引脚10 初始电平: 高(上电即使能1.2V) */
#define SV_IO_OUT_PIN10_OUT_TYPE_CFG   SV_GPIO_OUT_TYPE_PP     /* IO输出引脚10 输出类型: 推挽 */

#define SV_IO_OUT_PIN11_GPIO_PIN_CFG   120                     /* IO输出引脚11 物理GPIO号: PB24 (USB_PWR_EN, USB供电使能) */
#define SV_IO_OUT_PIN11_PULL_CFG       SV_GPIO_PULL_NONE       /* IO输出引脚11 上下拉: 无 */
#define SV_IO_OUT_PIN11_INIT_LEVEL_CFG SV_GPIO_LEVEL_HIGH      /* IO输出引脚11 初始电平: 高(USB口常供电) */
#define SV_IO_OUT_PIN11_OUT_TYPE_CFG   SV_GPIO_OUT_TYPE_PP     /* IO输出引脚11 输出类型: 推挽 */

/* ================================11、PULSE_IN 配置======================================*/
#include "common_pulse_in.h"  /* 引入 SV_PULSE_IN_MODE_xxx / SV_PULSE_IN_EDGE_xxx 等枚举常量 */
#include "common_gpio.h"      /* 引入 SV_GPIO_AF_GPTMRx_xxx 引脚复用枚举常量 */

/* ---------- PULSE_IN 逻辑通道0 板级硬件参数（通道映射表，仅 CH0 已定义） ---------- */
#define SV_PULSE_IN_CH0_GPIO_PIN_CFG       97                              /* 脉冲输入引脚0 物理GPIO号(PB_01) */
#define SV_PULSE_IN_CH0_GPIO_FUNC_CFG      SV_GPIO_AF_GPTMR3_CAPT_2       /* 引脚复用功能(仅供文档参考, 实际AF由HAL按physical_ch决定) */
#define SV_PULSE_IN_CH0_PHYSICAL_CH_CFG    SV_PULSE_IN_PHYSICAL_CH(3, 2)  /* 统一物理通道号: GPTMR3_CH2 (0~31, O(1)资源表索引) */
#define SV_PULSE_IN_CH0_MODE_CFG           SV_PULSE_IN_MODE_FREQUENCY     /* 工作模式: 频率测量 */
#define SV_PULSE_IN_CH0_EDGE_CFG           SV_PULSE_IN_EDGE_RISING        /* 边沿触发: 上升沿(单边沿, 相邻两次=完整周期) */
#define SV_PULSE_IN_CH0_POLARITY_CFG       SV_PULSE_IN_POLARITY_HIGH      /* 输入极性: 高电平有效 */
#define SV_PULSE_IN_CH0_FILTER_MODE_CFG    SV_PULSE_IN_FILTER_DIGITAL     /* 滤波模式: 数字滤波 */
#define SV_PULSE_IN_CH0_FILTER_TIME_US_CFG 0                              /* 滤波时间(us): 0=关闭滤波(避免漏捕高频) */
#define SV_PULSE_IN_CH0_MAX_COUNT_CFG      0                              /* 最大计数值: 0=无限计数 */
#define SV_PULSE_IN_CH0_AUTO_RELOAD_CFG    SV_FALSE                       /* 自动重载: 禁用 */

/* ---------- PULSE_IN 默认配置（BSP层静态参考值, 各通道共用） ---------- */
#define SV_PULSE_IN_DEFAULT_EDGE_CFG       SV_PULSE_IN_EDGE_RISING /* 边沿触发类型: 上升沿 */

/* ================================12、PWM 配置======================================*/
#include "common_pwm.h"    /* 引入 SV_PWM_POLARITY_xxx / SV_PWM_ALIGN_xxx 等枚举常量 */
#include "common_gpio.h"   /* 引入 SV_GPIO_AF_GPTMRx_COMP_y 引脚复用枚举常量 */

/* ---------- PWM 逻辑通道0 板级硬件参数（通道映射表） ---------- */
#define SV_PWM_CH0_PHYSICAL_CH_CFG     SV_PWM_PHYSICAL_CH(4, 1)    /* 物理通道号: GPTMR4_COMP_1 */
#define SV_PWM_CH0_GPIO_PIN_CFG        100                         /* PWM0 物理GPIO引脚号: PB04 (LCD_BL_PWM) */
#define SV_PWM_CH0_GPIO_FUNC_CFG       SV_GPIO_AF_GPTMR4_COMP_1    /* PWM0 引脚复用功能 */
#define SV_PWM_CH0_POLARITY_CFG        SV_PWM_POLARITY_NORMAL      /* 输出极性: 正常 */
#define SV_PWM_CH0_ALIGN_MODE_CFG      SV_PWM_ALIGN_EDGE           /* 对齐模式: 边沿对齐 */
#define SV_PWM_CH0_WORK_MODE_CFG       SV_PWM_MODE_INDEPENDENT     /* 工作模式: 独立模式 */

/* ---------- PWM 逻辑通道1 板级硬件参数 ---------- */
#define SV_PWM_CH1_PHYSICAL_CH_CFG     SV_PWM_PHYSICAL_CH(1, 2)    /* 物理通道号: GPTMR1_COMP_2 */
#define SV_PWM_CH1_GPIO_PIN_CFG        51                          /* PWM1 物理GPIO引脚号(PA51) */
#define SV_PWM_CH1_GPIO_FUNC_CFG       SV_GPIO_AF_GPTMR1_COMP_2    /* PWM1 引脚复用功能 */
#define SV_PWM_CH1_POLARITY_CFG        SV_PWM_POLARITY_NORMAL      /* 输出极性: 正常 */
#define SV_PWM_CH1_ALIGN_MODE_CFG      SV_PWM_ALIGN_EDGE           /* 对齐模式: 边沿对齐 */
#define SV_PWM_CH1_WORK_MODE_CFG       SV_PWM_MODE_INDEPENDENT     /* 工作模式: 独立模式 */

/* ---------- PWM 逻辑通道2 板级硬件参数 ---------- */
#define SV_PWM_CH2_PHYSICAL_CH_CFG     SV_PWM_PHYSICAL_CH(3, 1)    /* 物理通道号: GPTMR3_COMP_1 */
#define SV_PWM_CH2_GPIO_PIN_CFG        96                          /* PWM2 物理GPIO引脚号(PB00) */
#define SV_PWM_CH2_GPIO_FUNC_CFG       SV_GPIO_AF_GPTMR3_COMP_1    /* PWM2 引脚复用功能 */
#define SV_PWM_CH2_POLARITY_CFG        SV_PWM_POLARITY_NORMAL      /* 输出极性: 正常 */
#define SV_PWM_CH2_ALIGN_MODE_CFG      SV_PWM_ALIGN_EDGE           /* 对齐模式: 边沿对齐 */
#define SV_PWM_CH2_WORK_MODE_CFG       SV_PWM_MODE_INDEPENDENT     /* 工作模式: 独立模式 */

/* ---------- PWM 默认配置（BSP层静态参考值, 各通道共用） ---------- */
#define SV_PWM_DEFAULT_FREQ_CFG        2000                        /* 默认频率(Hz) */
#define SV_PWM_DEFAULT_DUTY_CFG        99                          /* 默认占空比(0-100) */

/* ================================13、RTC 配置======================================*/
#include "common_rtc.h"    /* 引入 SV_RTC_SOURCE_xxx / SV_RTC_COMM_xxx 等枚举常量 */
#include "common_i2c.h"    /* 引入 SV_I2C_MODE_NORMAL / SV_I2C_ADDR_7BIT 枚举常量 */
#include "common_spi.h"    /* 引入 SV_SPI_DEFAULT_MAX_HZ / SV_SPI_MODE_0 等枚举常量 */
#include "common_gpio.h"   /* 引入 SV_GPIO_AF_I2Cx_xxx / SV_GPIO_PULL_xxx 枚举常量 */
#include "sv_bsp_rtc.h"    /* 引入 sv_bsp_rtc_default_cfg_t / sv_bsp_rtc_init 等声明 */

/* ---------- RTC 外置引脚映射（I2C 通信引脚） ---------- */
#define SV_RTC_EXT_SCL_PIN_CFG         0U      /* 外置RTC SCL 引脚号(原理图未定, 暂占位) */
#define SV_RTC_EXT_SCL_FUNC_CFG        SV_GPIO_AF_I2C1_SCL     /* SCL 引脚复用功能 */
#define SV_RTC_EXT_SCL_PULL_CFG        SV_GPIO_PULL_UP          /* SCL 上下拉: 上拉 */
#define SV_RTC_EXT_SDA_PIN_CFG         0U      /* 外置RTC SDA 引脚号(原理图未定, 暂占位) */
#define SV_RTC_EXT_SDA_FUNC_CFG        SV_GPIO_AF_I2C1_SDA     /* SDA 引脚复用功能 */
#define SV_RTC_EXT_SDA_PULL_CFG        SV_GPIO_PULL_UP          /* SDA 上下拉: 上拉 */

/* ---------- RTC 默认设备配置（内置/外置路由 + 通信参数） ---------- */
#define SV_RTC_DEFAULT_SOURCE_CFG      SV_RTC_SOURCE_INTERNAL     /* 默认来源: 内置RTC */
#define SV_RTC_DEFAULT_COMM_CFG        SV_RTC_COMM_NONE          /* 默认通信总线: 无(内置) */
#define SV_RTC_DEFAULT_CHIP_TYPE_CFG   SV_RTC_CHIP_NONE          /* 默认外置芯片: 无 */
#define SV_RTC_I2C_PHYSICAL_CHANNEL_CFG   1    /* 外置RTC I2C 物理通道: I2C1 */
#define SV_RTC_SPI_PHYSICAL_CHANNEL_CFG   1    /* 外置RTC SPI 物理通道: SPI1 */
#define SV_RTC_DEV_ADDR_CFG            0x51U                     /* 外置RTC 7位从机地址 */
#define SV_RTC_I2C_SPEED_CFG           SV_I2C_MODE_NORMAL        /* I2C 速率: 标准模式 */
#define SV_RTC_I2C_ADDR_MODE_CFG       SV_I2C_ADDR_7BIT         /* I2C 寻址: 7位地址 */
#define SV_RTC_I2C_TIMEOUT_MS_CFG      100U                      /* I2C 超时(ms) */
#define SV_RTC_SPI_MAX_HZ_CFG          SV_SPI_DEFAULT_MAX_HZ     /* SPI 最大速率(Hz) */
#define SV_RTC_SPI_MODE_CFG            SV_SPI_MODE_0             /* SPI 模式: MODE0 */
#define SV_RTC_SPI_BIT_ORDER_CFG       SV_SPI_MSB_FIRST          /* SPI 位序: MSB 优先 */
#define SV_RTC_SPI_ROLE_CFG            SV_SPI_ROLE_MASTER        /* SPI 角色: 主机 */
#define SV_RTC_SPI_DATA_WIDTH_CFG      SV_SPI_DEFAULT_DATA_WIDTH /* SPI 数据位宽 */

/* ================================14、SLEEP 配置======================================*/
#include "common_sleep.h"  /* 引入 SV_SLEEP_MODE_xxx / SV_SLEEP_WAKEUP_xxx 等枚举常量 */
#include "common_gpio.h"   /* 引入 SV_GPIO_PULL_xxx 引脚上下拉枚举常量 */

/* ---------- SLEEP 唤醒通道0 板级硬件参数 ---------- */
#define SV_SLEEP_CH0_PHYSICAL_CH_CFG   SV_SLEEP_GET_PHYSICAL_CH(59)   /* 物理通道号(对应 s_sleep_resource 下标): PB59 */
#define SV_SLEEP_CH0_GPIO_PIN_CFG      155                           /* 唤醒脚 GPIO 引脚号(RT-Thread pin, PB59=155) */
#define SV_SLEEP_CH0_GPIO_PULL_CFG     SV_GPIO_PULL_DOWN              /* 引脚上下拉: 下拉 */
#define SV_SLEEP_CH0_MODE_CFG          SV_SLEEP_MODE_SHUTDOWN         /* 休眠方式: 关机 */
#define SV_SLEEP_CH0_WAKEUP_SRC_CFG    SV_SLEEP_WAKEUP_SRC_IO         /* 唤醒源: IO 唤醒 */
#define SV_SLEEP_CH0_WAKEUP_MODE_CFG   SV_SLEEP_WAKEUP_MODE_POS_EDGE  /* 唤醒模式: 上升沿唤醒 */

/* ---------- SLEEP 唤醒通道1 板级硬件参数 ---------- */
#define SV_SLEEP_CH1_PHYSICAL_CH_CFG   SV_SLEEP_GET_PHYSICAL_CH(57)   /* 物理通道号(对应 s_sleep_resource 下标): PB57 */
#define SV_SLEEP_CH1_GPIO_PIN_CFG      153                           /* 唤醒脚 GPIO 引脚号(RT-Thread pin, PB57=153) */
#define SV_SLEEP_CH1_GPIO_PULL_CFG     SV_GPIO_PULL_DOWN              /* 引脚上下拉: 下拉 */
#define SV_SLEEP_CH1_MODE_CFG          SV_SLEEP_MODE_SHUTDOWN         /* 休眠方式: 关机 */
#define SV_SLEEP_CH1_WAKEUP_SRC_CFG    SV_SLEEP_WAKEUP_SRC_IO         /* 唤醒源: IO 唤醒 */
#define SV_SLEEP_CH1_WAKEUP_MODE_CFG   SV_SLEEP_WAKEUP_MODE_POS_EDGE  /* 唤醒模式: 上升沿唤醒 */

/* ================================15、NVM 配置======================================*/
#include "sv_bsp_nvm_cfg.h"  /* 引入 BSP 层 NVM 板级配置 */
#include "common_nvm.h"      /* 引入 NVM 公共枚举/错误码 (sv_nvm_model_t / sv_nvm_type_t / sv_nvm_comm_t / sv_nvm_err_t) */
#include "common_i2c.h"      /* 引入 SV_I2C_MODE_xxx / SV_I2C_ADDR_xxx 等枚举常量 */

/* ---------- NVM 默认芯片/通信/总线参数 ---------- */
#define SV_NVM_DEFAULT_MODEL_CFG            SV_NVM_MODEL_AT24C08   /* 默认 NVM 芯片型号: AT24C08 */
#define SV_NVM_DEFAULT_TYPE_CFG             SV_NVM_TYPE_ONBOARD    /* 默认 NVM 类型: 板载 */
#define SV_NVM_DEFAULT_COMM_CFG             SV_NVM_COMM_I2C        /* 默认通信方式: I2C */
#define SV_NVM_DEFAULT_COMM_CHANNEL_CFG     0U                         /* 默认通信通道号: I2C0 */
#define SV_NVM_DEFAULT_DEV_ADDR_CFG         0x50U                      /* 默认 EEPROM 器件地址基址 (AT24C08: A2~A0=0) */
#define SV_NVM_DEFAULT_I2C_SPEED_CFG        SV_I2C_MODE_NORMAL         /* 默认 I2C 速度模式: 标准模式 */
#define SV_NVM_DEFAULT_I2C_ADDR_MODE_CFG    SV_I2C_ADDR_7BIT           /* 默认 I2C 寻址模式: 7位地址 */
#define SV_NVM_DEFAULT_I2C_TIMEOUT_CFG      100U                       /* 默认 I2C 超时(ms) */
#define SV_NVM_DEFAULT_TOTAL_SIZE_CFG       1024U                      /* 默认 NVM 总容量(字节): 由配置工具下发 */
#define SV_NVM_DEFAULT_PAGE_SIZE_CFG        16U                        /* 默认 NVM 物理页大小(字节): AT24C08/AT24C16 均为16B */

/* ---------- MCU 扩展 NVM 板级分区参数 ---------- */
#define SV_NVM_EXT_NVM_START_ADDR_CFG       0x80100000U               /* 扩展 NVM 分区起始地址 */
#define SV_NVM_EXT_NVM_SECTOR_BUF_SIZE_CFG  8192U                      /* 扇区读写缓冲区(最大扇区大小) */
#define SV_NVM_EXT_NVM_TOTAL_SIZE_CFG       (256U * 1024U)            /* 扩展 NVM 总容量(256KB) */
#define SV_NVM_EXT_NVM_PAGE_SIZE_CFG        256U                       /* 扩展 NVM 页大小(字节) */

/* ---------- 板载 NVM I2C 引脚映射 (EEPROM I2C0) ---------- */
#define SV_NVM_I2C_SCL_PIN_CFG        56                      /* NVM SCL 引脚号: 56 (I2C0) */
#define SV_NVM_I2C_SCL_FUNC_CFG       SV_GPIO_AF_I2C0_SCL     /* SCL 引脚复用功能 */
#define SV_NVM_I2C_SCL_PULL_CFG       SV_GPIO_PULL_NONE       /* SCL 上下拉: 无 */
#define SV_NVM_I2C_SDA_PIN_CFG        55                      /* NVM SDA 引脚号: 55 (I2C0) */
#define SV_NVM_I2C_SDA_FUNC_CFG       SV_GPIO_AF_I2C0_SDA     /* SDA 引脚复用功能 */
#define SV_NVM_I2C_SDA_PULL_CFG       SV_GPIO_PULL_NONE       /* SDA 上下拉: 无 */

/* ================================16、蓝牙(BLUETOOTH) 配置======================================*/
#include "sever_common_bluetooth.h"   /* 引入 SV_BT_MODE_xxx / SV_BT_MODULE_xxx 等枚举常量 */
#include "common_uart.h"        /* 引入 SV_UART_DATA_BITS_xxx / SV_UART_PARITY_xxx 等枚举常量 */
#include "common_i2c.h"         /* 引入 SV_I2C_MODE_xxx / SV_I2C_ADDR_xxx 等枚举常量 */
#include "common_typedefs.h"    /* 引入 SV_TRUE / SV_FALSE 等布尔常量 */

/* ---------- 蓝牙工作模式 ---------- */
#define SV_BT_CFG_MODE_CFG            SV_BT_MODE_CHIP            /* 工作模式: 板载芯片 */
#define SV_BT_CFG_MODULE_TYPE_CFG    SV_BT_MODULE_BT936E        /* 蓝牙模组型号: BT936E (UART链路) */

/* ---------- UART 通信参数 ---------- */
#define SV_BT_UART_TX_PIN_CFG         78                      /* UART TX 引脚号(PI06) */
#define SV_BT_UART_TX_FUNC_CFG        SV_GPIO_AF_UART1_TXD    /* UART TX 引脚复用功能 */
#define SV_BT_UART_TX_PULL_CFG        SV_GPIO_PULL_NONE       /* UART TX 上下拉: 无 */
#define SV_BT_UART_RX_PIN_CFG         79                      /* UART RX 引脚号(PI07) */
#define SV_BT_UART_RX_FUNC_CFG        SV_GPIO_AF_UART1_RXD    /* UART RX 引脚复用功能 */
#define SV_BT_UART_RX_PULL_CFG        SV_GPIO_PULL_NONE       /* UART RX 上下拉: 无 */
#define SV_BT_UART_PHYSICAL_CHANNEL_CFG  1    /* UART 物理通道: UART1 */
#define SV_BT_UART_BAUDRATE_CFG          115200U                  /* UART 波特率 */
#define SV_BT_UART_DATA_BITS_CFG         SV_UART_DATA_BITS_8       /* UART 数据位: 8 位 */
#define SV_BT_UART_STOP_BITS_CFG         SV_UART_STOP_BITS_1       /* UART 停止位: 1 位 */
#define SV_BT_UART_PARITY_CFG            SV_UART_PARITY_NONE       /* UART 校验位: 无校验 */
#define SV_BT_UART_FLOW_CONTROL_CFG      SV_UART_FLOW_CONTROL_NONE /* UART 流控: 无流控 */
#define SV_BT_UART_FIFO_EN_CFG           SV_TRUE                  /* UART FIFO 使能 */
#define SV_BT_UART_DMA_EN_CFG            SV_TRUE                  /* UART DMA 使能 */
#define SV_BT_UART_TX_FIFO_LEVEL_CFG     2U                      /* UART TX FIFO 触发水平 */
#define SV_BT_UART_RX_FIFO_LEVEL_CFG     2U                      /* UART RX FIFO 触发水平 */

/* ---------- I2C 通信参数 ---------- */
#define SV_BT_I2C_PHYSICAL_CHANNEL_CFG  SV_HAL_I2C_CHANNEL_0     /* I2C 物理通道: I2C0 */
#define SV_BT_I2C_SLAVE_ADDR_CFG        0x50U                    /* I2C 从机地址 */
#define SV_BT_I2C_SPEED_MODE_CFG        SV_I2C_MODE_FAST         /* I2C 速率: 快速模式 */
#define SV_BT_I2C_ADDRESSING_CFG        SV_I2C_ADDR_7BIT         /* I2C 寻址: 7位地址 */

/* ================================17、WIFI(SWT6621S/SDIO2) 配置======================================*/
/* 模组型号: SWT6621S (SDIO 接口, 走 SDIO2/SDC0)
 * 引脚依据:
 *   1) SDK 同芯片族参考板 customer/boards/sf32lb58-core_n16r32n1/hcpu/board.conf
 *      —— 该板启用 BSP_USING_SDIO + BSP_USING_SDMMC2 + BSP_WIFI_SWT6621, 并定义
 *         CONFIG_WIFI_WAKEUP_OUT_PIN=69 / CONFIG_WIFI_WAKEUP_IN_PIN=68 /
 *         CONFIG_WIFI_POWER_PIN=85 (SDK 中 85<GPIO1_PIN_NUM(96) 即 PA85)
 *   2) SDK 板级 customer/boards/sf32lb58-core_base/bsp_pinmux.c:BSP_sd2_pinmux_config()
 *      —— SDIO2 信号脚: SD2_CMD/DIO1/DIO0/CLK/DIO2/DIO3 = PA70/PA75/PA76/PA77/PA79/PA81
 *   3) 本工程交叉验证 sv_hal/SICHE/hal_gpio_cfg.c —— SV_GPIO_AF_SDC0_*(SDIO2)
 *      仅 PA70/PA75/PA76/PA77/PA79/PA81 支持, 与上述信号脚一一对应
 *   4) 本板管脚表 SVLB586-7.0TFT Cluster_V1 已核对:
 *      SD2_CLK/CMD/DIO0/DIO1/DIO2/DIO3 = PA77/PA70/PA76/PA75/PA79/PA81 (完全一致);
 *      控制脚 = PB58(WIFI/BT_EN) / PB59(MCU_WAKE_BT) / PB57(WIFI_WAKE_HOST)
 */
#include "common_gpio.h"   /* 引入 SV_GPIO_AF_SDC0_xxx / SV_GPIO_PULL_xxx 引脚复用枚举常量 */

/* ---------- SDIO2 信号脚 (4-bit 总线, 复用模式) ---------- */
#define SV_WIFI_SDIO_CLK_PIN_CFG      77                       /* SDIO2 CLK  : PA77 */
#define SV_WIFI_SDIO_CLK_FUNC_CFG     SV_GPIO_AF_SDC0_CLK      /* CLK 引脚复用功能 */
#define SV_WIFI_SDIO_CLK_PULL_CFG     SV_GPIO_PULL_NONE        /* CLK 上下拉: 无 */
#define SV_WIFI_SDIO_CMD_PIN_CFG      70                       /* SDIO2 CMD  : PA70 */
#define SV_WIFI_SDIO_CMD_FUNC_CFG     SV_GPIO_AF_SDC0_CMD      /* CMD 引脚复用功能 */
#define SV_WIFI_SDIO_CMD_PULL_CFG     SV_GPIO_PULL_UP          /* CMD 上下拉: 上拉 */
#define SV_WIFI_SDIO_D0_PIN_CFG       76                       /* SDIO2 DATA0: PA76 */
#define SV_WIFI_SDIO_D0_FUNC_CFG      SV_GPIO_AF_SDC0_DATA_0   /* DATA0 引脚复用功能 */
#define SV_WIFI_SDIO_D0_PULL_CFG      SV_GPIO_PULL_UP          /* DATA0 上下拉: 上拉 */
#define SV_WIFI_SDIO_D1_PIN_CFG       75                       /* SDIO2 DATA1: PA75 */
#define SV_WIFI_SDIO_D1_FUNC_CFG      SV_GPIO_AF_SDC0_DATA_1   /* DATA1 引脚复用功能 */
#define SV_WIFI_SDIO_D1_PULL_CFG      SV_GPIO_PULL_UP          /* DATA1 上下拉: 上拉 */
#define SV_WIFI_SDIO_D2_PIN_CFG       79                       /* SDIO2 DATA2: PA79 */
#define SV_WIFI_SDIO_D2_FUNC_CFG      SV_GPIO_AF_SDC0_DATA_2   /* DATA2 引脚复用功能 */
#define SV_WIFI_SDIO_D2_PULL_CFG      SV_GPIO_PULL_UP          /* DATA2 上下拉: 上拉 */
#define SV_WIFI_SDIO_D3_PIN_CFG       81                       /* SDIO2 DATA3: PA81 */
#define SV_WIFI_SDIO_D3_FUNC_CFG      SV_GPIO_AF_SDC0_DATA_3   /* DATA3 引脚复用功能 */
#define SV_WIFI_SDIO_D3_PULL_CFG      SV_GPIO_PULL_UP          /* DATA3 上下拉: 上拉 */

/* ---------- 模组控制脚 (普通 GPIO; 引脚号统一由板级 IO 池定义, 本处仅作别名) ---------- */
#define SV_WIFI_POWER_PIN_CFG         SV_IO_OUT_PIN4_GPIO_PIN_CFG  /* WIFI/BT_EN: PB58 (输出, 高有效; 引脚号见 IO 输出 PIN4) */
#define SV_WIFI_WAKEUP_OUT_PIN_CFG    SV_IO_OUT_PIN5_GPIO_PIN_CFG  /* MCU_WAKE_BT: PB59 (输出, 主机→模组; 引脚号见 IO 输出 PIN5) */
#define SV_WIFI_WAKEUP_IN_PIN_CFG     SV_IO_IN_PIN3_GPIO_PIN_CFG   /* WIFI_WAKE_HOST: PB57 (输入, 模组→主机; 引脚号见 IO 输入 PIN3) */

/* ---------- 模组与 SDIO 控制器 ---------- */
#include "common_wifi.h"       /* 引入 sv_wifi_role_t (STA/SoftAP) */
#include "hal_common_sdio.h"   /* 引入 sv_hal_sdio_channel_t (SDIO 控制器枚举) */
#define SV_WIFI_DEV_NAME_CFG          "wlan1"                  /* SDK aic8800d40 注册的 AP_ONLY WLAN 设备名 (AP 模式须用 wlan1, wlan0 为 STA_ONLY) */
#define SV_WIFI_SDIO_CHANNEL_CFG      SV_HAL_SDIO_CHANNEL_SDIO2 /* SDIO 控制器物理通道: 模组挂 SDIO2 */

/* ---------- 业务参数 (SoftAP 释放热点 + 设备作 TCP 服务端等投屏端连入推流) ---------- */
#define SV_WIFI_ROLE_CFG              SV_WIFI_ROLE_SOFTAP      /* 工作角色: 软 AP (设备释放热点) */
#define SV_WIFI_SSID_CFG              "SVCAST_0001"            /* 本设备热点 SSID (上层配置: 热点名 S) */
#define SV_WIFI_PASSWORD_CFG          ""                       /* 本设备热点密码 (空=nopass 开放网络, 上层配置: 加密 2-nopass) */
#define SV_WIFI_CHANNEL_CFG           6U                       /* 热点信道 (rt_wlan_start_ap 固定用 6, 与 SDK 一致) */
#define SV_WIFI_SERVER_IP_CFG         "192.168.13.1"           /* AP 网关 IP (= SDK lwip DHCPD_SERVER_IP; 上层配置: IP 地址) */
#define SV_WIFI_SERVER_PORT_CFG       2025U                    /* TCP 服务端监听端口 (上层配置: 端口 Port) */
#define SV_WIFI_FRAME_MAX_CFG         (128U * 1024U)           /* 单帧显示数据最大长度 (字节, 800x480 复杂JPEG可达68KB+需128KB) */

#endif /* __SV_BSP_COMMON_CFG_H__ */
