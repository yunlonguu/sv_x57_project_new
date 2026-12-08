/**
 * @file sv_bsp_lcd_cfg.c
 * @brief LCD板级引脚映射表数据定义与查询实现
 * @date 2026-06-02
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_bsp_lcd_cfg.h"

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 私有数据 — RGB 接口引脚映射表
 * ====================================================================== */

/**
 * @brief LCD RGB565 24bit 接口引脚数组
 * @note 使用 DIS0 复用功能: CLK/EN/HSYNC/VSYNC + R[7:0] + G[7:0] + B[7:0]
 *       FIXME: 引脚编号需根据实际板级原理图填充
 */
static const sv_bsp_lcd_pin_t s_lcd_rgb_pins[] = {
    /* 控制信号 */
    { .gpio_pin = SV_LCD_RGB_CLK_PIN_CFG, .alt_func = SV_LCD_RGB_CLK_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* PCLK   : PA12 */
    { .gpio_pin = SV_LCD_RGB_EN_PIN_CFG, .alt_func = SV_LCD_RGB_EN_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* DE     : PA13 */
    { .gpio_pin = SV_LCD_RGB_HSYNC_PIN_CFG, .alt_func = SV_LCD_RGB_HSYNC_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* HSYNC  : PA14 */
    { .gpio_pin = SV_LCD_RGB_VSYNC_PIN_CFG, .alt_func = SV_LCD_RGB_VSYNC_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* VSYNC  : PA15 */
    /* R[7:0] */
    { .gpio_pin = SV_LCD_RGB_R0_PIN_CFG, .alt_func = SV_LCD_RGB_R0_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* PA22 */
    { .gpio_pin = SV_LCD_RGB_R1_PIN_CFG, .alt_func = SV_LCD_RGB_R1_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* PA23 */
    { .gpio_pin = SV_LCD_RGB_R2_PIN_CFG, .alt_func = SV_LCD_RGB_R2_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* PA24 */
    { .gpio_pin = SV_LCD_RGB_R3_PIN_CFG, .alt_func = SV_LCD_RGB_R3_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* PA25 */
    { .gpio_pin = SV_LCD_RGB_R4_PIN_CFG, .alt_func = SV_LCD_RGB_R4_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* PA26 */
    { .gpio_pin = SV_LCD_RGB_R5_PIN_CFG, .alt_func = SV_LCD_RGB_R5_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* PA27 */
    { .gpio_pin = SV_LCD_RGB_R6_PIN_CFG, .alt_func = SV_LCD_RGB_R6_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* PA43 */
    { .gpio_pin = SV_LCD_RGB_R7_PIN_CFG, .alt_func = SV_LCD_RGB_R7_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* PA44 */
    /* G[7:0] */
    { .gpio_pin = SV_LCD_RGB_G0_PIN_CFG, .alt_func = SV_LCD_RGB_G0_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* PA45 */
    { .gpio_pin = SV_LCD_RGB_G1_PIN_CFG, .alt_func = SV_LCD_RGB_G1_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* PA46 */
    { .gpio_pin = SV_LCD_RGB_G2_PIN_CFG, .alt_func = SV_LCD_RGB_G2_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* PA47 */
    { .gpio_pin = SV_LCD_RGB_G3_PIN_CFG, .alt_func = SV_LCD_RGB_G3_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* PA48 */
    { .gpio_pin = SV_LCD_RGB_G4_PIN_CFG, .alt_func = SV_LCD_RGB_G4_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* PA50 */
    { .gpio_pin = SV_LCD_RGB_G5_PIN_CFG, .alt_func = SV_LCD_RGB_G5_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* PA53 */
    { .gpio_pin = SV_LCD_RGB_G6_PIN_CFG, .alt_func = SV_LCD_RGB_G6_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* PA54 */
    { .gpio_pin = SV_LCD_RGB_G7_PIN_CFG, .alt_func = SV_LCD_RGB_G7_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* PA55 */
    /* B[7:0] */
    { .gpio_pin = SV_LCD_RGB_B0_PIN_CFG, .alt_func = SV_LCD_RGB_B0_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* PA56 */
    { .gpio_pin = SV_LCD_RGB_B1_PIN_CFG, .alt_func = SV_LCD_RGB_B1_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* PA57 */
    { .gpio_pin = SV_LCD_RGB_B2_PIN_CFG, .alt_func = SV_LCD_RGB_B2_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* PA58 */
    { .gpio_pin = SV_LCD_RGB_B3_PIN_CFG, .alt_func = SV_LCD_RGB_B3_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* PA61 */
    { .gpio_pin = SV_LCD_RGB_B4_PIN_CFG, .alt_func = SV_LCD_RGB_B4_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* PA62 */
    { .gpio_pin = SV_LCD_RGB_B5_PIN_CFG, .alt_func = SV_LCD_RGB_B5_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* PA63 */
    { .gpio_pin = SV_LCD_RGB_B6_PIN_CFG, .alt_func = SV_LCD_RGB_B6_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* PA65 */
    { .gpio_pin = SV_LCD_RGB_B7_PIN_CFG, .alt_func = SV_LCD_RGB_B7_FUNC_CFG, .pull = SV_LCD_RGB_PULL_CFG },  /* PA67 */
};

/**
 * @brief LCD RGB565 接口引脚映射表
 */
static const sv_bsp_lcd_pin_map_t s_lcd_pin_map_rgb = {
    .interface = SV_LCD_IF_RGB,
    .pin_count = sizeof(s_lcd_rgb_pins) / sizeof(s_lcd_rgb_pins[0]),
    .pins      = s_lcd_rgb_pins,
};

/* FIXME: MIPI DSI 差分引脚组 — 待实际板级原理图确定后填充 */
static const sv_bsp_lcd_pin_t s_lcd_mipi_pins[] = {
    /* 预留: CLKP/N, D0P/N, D1P/N, D2P/N, D3P/N */
    /* 背光控制 */
    { .gpio_pin = SV_LCD_MIPI_BL_EN_PIN_CFG, .alt_func = SV_LCD_MIPI_BL_EN_FUNC_CFG, .pull = SV_LCD_BL_PULL_CFG },  /* FIXME: BL_EN     */
    { .gpio_pin = SV_LCD_MIPI_BL_PWM_PIN_CFG, .alt_func = SV_LCD_MIPI_BL_PWM_FUNC_CFG, .pull = SV_LCD_BL_PULL_CFG },  /* FIXME: BL_PWM    */
};
static const sv_bsp_lcd_pin_map_t s_lcd_pin_map_mipi = {
    .interface = SV_LCD_IF_MIPI,
    .pin_count = sizeof(s_lcd_mipi_pins) / sizeof(s_lcd_mipi_pins[0]),
    .pins      = s_lcd_mipi_pins,
};

/* FIXME: LVDS 差分引脚组 — 待实际板级原理图确定后填充 */
static const sv_bsp_lcd_pin_t s_lcd_lvds_pins[] = {
    /* 预留: CLKP/N, D0P/N ~ D3P/N (4 Lanes) */
    /* 背光控制 */
    { .gpio_pin = SV_LCD_LVDS_BL_EN_PIN_CFG, .alt_func = SV_LCD_LVDS_BL_EN_FUNC_CFG, .pull = SV_LCD_BL_PULL_CFG },  /* FIXME: BL_EN     */
    { .gpio_pin = SV_LCD_LVDS_BL_PWM_PIN_CFG, .alt_func = SV_LCD_LVDS_BL_PWM_FUNC_CFG, .pull = SV_LCD_BL_PULL_CFG },  /* FIXME: BL_PWM    */
};
static const sv_bsp_lcd_pin_map_t s_lcd_pin_map_lvds = {
    .interface = SV_LCD_IF_LVDS,
    .pin_count = sizeof(s_lcd_lvds_pins) / sizeof(s_lcd_lvds_pins[0]),
    .pins      = s_lcd_lvds_pins,
};

/**
 * @brief LCD接口引脚映射查找表
 */
static const sv_bsp_lcd_pin_map_t *s_lcd_pin_map_table[SV_LCD_IF_MAX] = {
    [SV_LCD_IF_RGB]  = &s_lcd_pin_map_rgb,
    [SV_LCD_IF_MIPI] = &s_lcd_pin_map_mipi,
    [SV_LCD_IF_LVDS] = &s_lcd_pin_map_lvds,
};

/* ======================================================================
 * 私有数据 — 视频通道引脚映射表 (通道0 + 通道1 两组)
 * ====================================================================== */
#define SV_BSP_LCD_VIDEO_MAX_CH   2   /* 视频最大通道数 */

/**
 * @brief 视频通道0 引脚数组 (I2C0解码器通信 + CAM0 BT656视频数据)
 * @note I2C0用于解码器通信: SCL + SDA
 *       CAM0用于BT656并行数据: PIXCLK/HSYNC/VSYNC + D[2:9]
 *       FIXME: 引脚编号需根据实际板级原理图填充
 */
static const sv_bsp_lcd_video_pin_t s_video0_pins[] = {
    /* ---- 解码器 I2C0 通信引脚 ---- */
    { .gpio_pin = SV_LCD_VIDEO0_I2C_SCL_PIN_CFG, .alt_func = SV_LCD_VIDEO0_I2C_SCL_FUNC_CFG, .pull = SV_LCD_VIDEO_I2C_PULL_CFG },
    { .gpio_pin = SV_LCD_VIDEO0_I2C_SDA_PIN_CFG, .alt_func = SV_LCD_VIDEO0_I2C_SDA_FUNC_CFG, .pull = SV_LCD_VIDEO_I2C_PULL_CFG },
    /* ---- CAM0 BT656 视频数据引脚 ---- */
    { .gpio_pin = SV_LCD_VIDEO0_CAM_PIXCLK_PIN_CFG, .alt_func = SV_LCD_VIDEO0_CAM_PIXCLK_FUNC_CFG, .pull = SV_LCD_VIDEO_CAM_PULL_CFG },
    { .gpio_pin = SV_LCD_VIDEO0_CAM_HSYNC_PIN_CFG, .alt_func = SV_LCD_VIDEO0_CAM_HSYNC_FUNC_CFG, .pull = SV_LCD_VIDEO_CAM_PULL_CFG },
    { .gpio_pin = SV_LCD_VIDEO0_CAM_VSYNC_PIN_CFG, .alt_func = SV_LCD_VIDEO0_CAM_VSYNC_FUNC_CFG, .pull = SV_LCD_VIDEO_CAM_PULL_CFG },
    { .gpio_pin = SV_LCD_VIDEO0_CAM_D2_PIN_CFG, .alt_func = SV_LCD_VIDEO0_CAM_D2_FUNC_CFG, .pull = SV_LCD_VIDEO_CAM_PULL_CFG },
    { .gpio_pin = SV_LCD_VIDEO0_CAM_D3_PIN_CFG, .alt_func = SV_LCD_VIDEO0_CAM_D3_FUNC_CFG, .pull = SV_LCD_VIDEO_CAM_PULL_CFG },
    { .gpio_pin = SV_LCD_VIDEO0_CAM_D4_PIN_CFG, .alt_func = SV_LCD_VIDEO0_CAM_D4_FUNC_CFG, .pull = SV_LCD_VIDEO_CAM_PULL_CFG },
    { .gpio_pin = SV_LCD_VIDEO0_CAM_D5_PIN_CFG, .alt_func = SV_LCD_VIDEO0_CAM_D5_FUNC_CFG, .pull = SV_LCD_VIDEO_CAM_PULL_CFG },
    { .gpio_pin = SV_LCD_VIDEO0_CAM_D6_PIN_CFG, .alt_func = SV_LCD_VIDEO0_CAM_D6_FUNC_CFG, .pull = SV_LCD_VIDEO_CAM_PULL_CFG },
    { .gpio_pin = SV_LCD_VIDEO0_CAM_D7_PIN_CFG, .alt_func = SV_LCD_VIDEO0_CAM_D7_FUNC_CFG, .pull = SV_LCD_VIDEO_CAM_PULL_CFG },
    { .gpio_pin = SV_LCD_VIDEO0_CAM_D8_PIN_CFG, .alt_func = SV_LCD_VIDEO0_CAM_D8_FUNC_CFG, .pull = SV_LCD_VIDEO_CAM_PULL_CFG },
    { .gpio_pin = SV_LCD_VIDEO0_CAM_D9_PIN_CFG, .alt_func = SV_LCD_VIDEO0_CAM_D9_FUNC_CFG, .pull = SV_LCD_VIDEO_CAM_PULL_CFG },
};

static const sv_bsp_lcd_video_pin_map_t s_video_pin_map_0 = {
    .video_ch  = 0,
    .pin_count = sizeof(s_video0_pins) / sizeof(s_video0_pins[0]),
    .pins      = s_video0_pins,
};

/**
 * @brief 视频通道1 引脚数组 (I2C1解码器通信 + CAM1 BT656视频数据)
 * @note I2C1用于解码器通信: SCL + SDA
 *       CAM1用于BT656并行数据: PIXCLK/HSYNC/VSYNC + D[2:9]
 *       FIXME: 引脚编号和复用功能需根据实际板级原理图填充
 */
static const sv_bsp_lcd_video_pin_t s_video1_pins[] = {
    /* ---- 解码器 I2C1 通信引脚 ---- */
    { .gpio_pin = SV_LCD_VIDEO1_I2C_SCL_PIN_CFG, .alt_func = SV_LCD_VIDEO1_I2C_SCL_FUNC_CFG, .pull = SV_LCD_VIDEO_I2C_PULL_CFG },
    { .gpio_pin = SV_LCD_VIDEO1_I2C_SDA_PIN_CFG, .alt_func = SV_LCD_VIDEO1_I2C_SDA_FUNC_CFG, .pull = SV_LCD_VIDEO_I2C_PULL_CFG },
    /* ---- CAM1 BT656 视频数据引脚 ---- */
    /* FIXME: CAM1_PIXCLK */ { .gpio_pin = SV_LCD_VIDEO1_CAM_PIXCLK_PIN_CFG, .alt_func = SV_LCD_VIDEO1_CAM_PIXCLK_FUNC_CFG, .pull = SV_LCD_VIDEO_CAM_PULL_CFG },
    /* FIXME: CAM1_HSYNC  */ { .gpio_pin = SV_LCD_VIDEO1_CAM_HSYNC_PIN_CFG, .alt_func = SV_LCD_VIDEO1_CAM_HSYNC_FUNC_CFG, .pull = SV_LCD_VIDEO_CAM_PULL_CFG },
    /* FIXME: CAM1_VSYNC  */ { .gpio_pin = SV_LCD_VIDEO1_CAM_VSYNC_PIN_CFG, .alt_func = SV_LCD_VIDEO1_CAM_VSYNC_FUNC_CFG, .pull = SV_LCD_VIDEO_CAM_PULL_CFG },
    /* FIXME: CAM1_D[2:9] */ { .gpio_pin = SV_LCD_VIDEO1_CAM_D2_PIN_CFG, .alt_func = SV_LCD_VIDEO1_CAM_D2_FUNC_CFG, .pull = SV_LCD_VIDEO_CAM_PULL_CFG },
    { .gpio_pin = SV_LCD_VIDEO1_CAM_D3_PIN_CFG, .alt_func = SV_LCD_VIDEO1_CAM_D3_FUNC_CFG, .pull = SV_LCD_VIDEO_CAM_PULL_CFG },
    { .gpio_pin = SV_LCD_VIDEO1_CAM_D4_PIN_CFG, .alt_func = SV_LCD_VIDEO1_CAM_D4_FUNC_CFG, .pull = SV_LCD_VIDEO_CAM_PULL_CFG },
    { .gpio_pin = SV_LCD_VIDEO1_CAM_D5_PIN_CFG, .alt_func = SV_LCD_VIDEO1_CAM_D5_FUNC_CFG, .pull = SV_LCD_VIDEO_CAM_PULL_CFG },
    { .gpio_pin = SV_LCD_VIDEO1_CAM_D6_PIN_CFG, .alt_func = SV_LCD_VIDEO1_CAM_D6_FUNC_CFG, .pull = SV_LCD_VIDEO_CAM_PULL_CFG },
    { .gpio_pin = SV_LCD_VIDEO1_CAM_D7_PIN_CFG, .alt_func = SV_LCD_VIDEO1_CAM_D7_FUNC_CFG, .pull = SV_LCD_VIDEO_CAM_PULL_CFG },
    { .gpio_pin = SV_LCD_VIDEO1_CAM_D8_PIN_CFG, .alt_func = SV_LCD_VIDEO1_CAM_D8_FUNC_CFG, .pull = SV_LCD_VIDEO_CAM_PULL_CFG },
    { .gpio_pin = SV_LCD_VIDEO1_CAM_D9_PIN_CFG, .alt_func = SV_LCD_VIDEO1_CAM_D9_FUNC_CFG, .pull = SV_LCD_VIDEO_CAM_PULL_CFG },
};

static const sv_bsp_lcd_video_pin_map_t s_video_pin_map_1 = {
    .video_ch  = 1,
    .pin_count = sizeof(s_video1_pins) / sizeof(s_video1_pins[0]),
    .pins      = s_video1_pins,
};

/**
 * @brief 视频引脚映射查找表 (按通道索引)
 */
static const sv_bsp_lcd_video_pin_map_t *s_video_pin_map_table[SV_BSP_LCD_VIDEO_MAX_CH] = {
    [0] = &s_video_pin_map_0,
    [1] = &s_video_pin_map_1,
};

/* ======================================================================
 * 公共函数实现 — 查询接口
 * ====================================================================== */

/**
 * @brief 根据LCD接口类型查询引脚映射表
 */
const sv_bsp_lcd_pin_map_t *sv_bsp_lcd_cfg_get_pin_map(sv_lcd_interface_t interface)
{
    if (interface >= SV_LCD_IF_MAX) {
        return NULL;
    }
    return s_lcd_pin_map_table[interface];
}

/**
 * @brief 根据视频通道号查询引脚映射表
 */
const sv_bsp_lcd_video_pin_map_t *sv_bsp_lcd_cfg_get_video_pin_map(sv_uint8_t video_ch)
{
    if (video_ch >= SV_BSP_LCD_VIDEO_MAX_CH) {
        return NULL;
    }
    return s_video_pin_map_table[video_ch];
}
