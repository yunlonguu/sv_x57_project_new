/**
 * @file sv_bsp_lcd.c
 * @brief LCD板级支持包实现 (空实现版本)
 * @date 2026-06-08
 * @note 功能暂未实现，保留默认配置数据和获取接口
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_bsp_lcd.h"
#include "sv_bsp_common_cfg.h"  /* 板级默认配置宏 (SV_LCD_*_CFG) */
#include "hal_lcd.h"
#include "hal_i2c.h"
#include "sv_tp2860_lib.h"
#include "hal_gpio.h"

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/**
 * @brief LCD模块初始化标志
 */
static sv_bool_t s_lcd_initialized = SV_FALSE;

/**
 * @brief 板载默认 LCD 配置（描述该 PCB 板连接的硬件）
 * @note 当前板载: 1920×720 ARGB8888 RGB屏 + 双TP2860解码器
 *       修改此配置可适配不同硬件板卡
 */
static const sv_bsp_lcd_default_cfg_t s_bsp_lcd_default_cfg = {
    /* ===== 主屏表: 板载 1920×720 ARGB8888 RGB 屏 (单通道 CH0) ===== */
    .lcd_table = {
        .count    = 1,                                        /* 主屏通道数: 1 */
        .channels = {
            {
                .channel = 0,                                 /* 主屏通道号: 0 */
                .enabled = SV_TRUE,                           /* 主屏启用      */
                .config = {
                    .interface = SV_LCD_INTERFACE_CFG,   /* 接口: RGB (24bit) */
                    .width     = SV_LCD_WIDTH_CFG,       /* 屏宽(取 rtconfig) */
                    .height    = SV_LCD_HEIGHT_CFG,      /* 屏高(取 rtconfig) */
                    .format    = SV_LCD_FORMAT_CFG,      /* 像素格式: ARGB8888 */
                    .timing = {
                        .pixel_clock = SV_LCD_PIXEL_CLOCK_CFG,  /* 像素时钟(Hz)   */
                        .h_active    = SV_LCD_H_ACTIVE_CFG,     /* 水平有效像素   */
                        .h_fp        = SV_LCD_H_FP_CFG,         /* 行前肩(像素)   */
                        .h_bp        = SV_LCD_H_BP_CFG,         /* 行后肩(像素)   */
                        .h_sync      = SV_LCD_H_SYNC_CFG,       /* 行同步脉宽     */
                        .v_active    = SV_LCD_V_ACTIVE_CFG,     /* 垂直有效行数   */
                        .v_fp        = SV_LCD_V_FP_CFG,         /* 场前肩(行)     */
                        .v_bp        = SV_LCD_V_BP_CFG,         /* 场后肩(行)     */
                        .v_sync      = SV_LCD_V_SYNC_CFG,       /* 场同步脉宽     */
                    },
                },
            },
        },
    },
    /* ===== UI 界面表: 与主屏同分辨率 (单通道 CH0) ===== */
    .ui_table = {
        .count    = 1,                                        /* UI 通道数: 1 */
        .channels = {
            {
                .channel = SV_LCD_UI_CH0,                     /* UI 通道: CH0 */
                .enabled = SV_TRUE,                           /* UI 启用      */
                .config = {
                    .interface = SV_LCD_INTERFACE_CFG,   /* 接口: RGB       */
                    .width     = SV_LCD_WIDTH_CFG,       /* UI 宽(同主屏)   */
                    .height    = SV_LCD_HEIGHT_CFG,      /* UI 高(同主屏)   */
                    .format    = SV_LCD_FORMAT_CFG,      /* 像素格式: ARGB8888 */
                },
            },
        },
    },
    /* ===== 视频通道表: 默认全部禁用 (count=0) ===== */
    .video_table = {
        .count    = 0,                                        /* 视频通道数: 0 (全部禁用) */
        .channels = {
            {   /* CH1: 默认禁用 */
                .channel      = SV_LCD_VIDEO_CH1,             /* 视频通道: CH1    */
                .format       = SV_LCD_VIDEO_CH1_FORMAT_CFG,   /* CH1 像素格式      */
                .width        = SV_LCD_VIDEO_CH1_WIDTH_CFG,    /* CH1 宽           */
                .height       = SV_LCD_VIDEO_CH1_HEIGHT_CFG,   /* CH1 高           */
                .enabled      = SV_FALSE,                     /* CH1 禁用         */
            },
            {   /* CH2: 默认禁用 */
                .channel      = SV_LCD_VIDEO_CH2,             /* 视频通道: CH2    */
                .format       = SV_LCD_VIDEO_CH2_FORMAT_CFG,   /* CH2 像素格式      */
                .width        = SV_LCD_VIDEO_CH2_WIDTH_CFG,    /* CH2 宽           */
                .height       = SV_LCD_VIDEO_CH2_HEIGHT_CFG,   /* CH2 高           */
                .enabled      = SV_FALSE,                     /* CH2 禁用         */
            },
        },
    },
};

/**
 * @brief 板载默认视频硬件通道配置
 * @note 每个通道独立配置解码器类型和通信方式
 *       decoder==NONE 表示该通道无需外接解码芯片
 * @note 由宏 BSP_LCD_ENABLE_BOARD_CFG 控制开关, 设为 0 禁用/1 启用
 */
static const sv_bsp_lcd_board_cfg_t s_bsp_def_board_lcd_cfg = {
    .channels = {
        {   /* [0] CH1 */
            .decoder    = SV_LCD_VIDEO_CH1_DECODER_CFG,    /* 通道 CH1 默认解码器: TP2860 */
            .comm       = SV_LCD_DECODER_COMM_I2C,          /* 解码器通信总线: I2C */
            .bus_cfg    = {
                .i2c = {
                    .physical_channel = SV_LCD_DECODER_I2C_CH1_CFG,          /* 解码器 CH1 I2C 通道: CH0 */
                    .speed_mode       = SV_LCD_DECODER_I2C_SPEED_CFG,        /* I2C 速度模式: 标准模式 */
                    .addressing       = SV_LCD_DECODER_I2C_ADDR_MODE_CFG,   /* I2C 寻址模式: 7位地址 */
                    .timeout_ms       = SV_LCD_DECODER_I2C_TIMEOUT_CFG,     /* I2C 超时(ms): 100 */
                },
            },
        },
        {   /* [1] CH2 */
            .decoder    = SV_LCD_VIDEO_CH2_DECODER_CFG,    /* 通道 CH2 默认解码器: TP2860 */
            .comm       = SV_LCD_DECODER_COMM_I2C,          /* 解码器通信总线: I2C */
            .bus_cfg    = {
                .i2c = {
                    .physical_channel = SV_LCD_DECODER_I2C_CH2_CFG,          /* 解码器 CH2 I2C 通道: CH1 */
                    .speed_mode       = SV_LCD_DECODER_I2C_SPEED_CFG,        /* I2C 速度模式: 标准模式 */
                    .addressing       = SV_LCD_DECODER_I2C_ADDR_MODE_CFG,    /* I2C 寻址模式: 7位地址 */
                    .timeout_ms       = SV_LCD_DECODER_I2C_TIMEOUT_CFG,      /* I2C 超时(ms): 100 */
                },
            },
        },
    },
};

/* ======================================================================
 * 私有函数 (Private Functions)
 * ====================================================================== */

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 获取板载默认 LCD 配置
 */
const sv_bsp_lcd_default_cfg_t *sv_bsp_lcd_get_default_cfg(void)
{
    return &s_bsp_lcd_default_cfg;
}

/**
 * @brief 获取板载硬件通道配置
 */
const sv_bsp_lcd_board_cfg_t *sv_bsp_lcd_get_board_cfg(void)
{
    return &s_bsp_def_board_lcd_cfg;
}

/**
 * @brief 配置LCD模块
 * @param[in] lcd_cfg LCD全量配置指针 (输入)
 * @retval SV_LCD_OK 成功
 * @retval SV_LCD_ERROR_PARAM 参数为空
 * @retval SV_LCD_ERROR_HARDWARE HAL层初始化失败
 * @note 初始化顺序: ①管脚 → ②HAL → ③解码器
 */
sv_lcd_err_t sv_bsp_lcd_config(sv_bsp_lcd_default_cfg_t *lcd_cfg)
{
    sv_lcd_err_t        ret         = SV_LCD_OK;
#if !SV_USE_SDK_LCD_CONFIG
    sv_io_in_err_t      gpio_ret    = SV_IO_IN_OK;
    sv_uint8_t          i;
    sv_uint8_t          j;
#endif

    /* --- 参数校验 --- */
    if (lcd_cfg == SV_NULL) {
        return SV_LCD_ERROR_PARAM;
    }

#if !SV_USE_SDK_LCD_CONFIG
    /* ==================================================================
     * 步骤①a: LCD 管脚初始化
     * 遍历 LCD 通道表，按 interface 查引脚映射表并逐引脚 hal_gpio_init()
     * ================================================================== */
    for (i = 0U; i < lcd_cfg->lcd_table.count; i++) {
        const sv_lcd_ch_cfg_t              *lcd_ch   = &lcd_cfg->lcd_table.channels[i];
        const sv_bsp_lcd_pin_map_t         *pin_map  = SV_NULL;

        if (lcd_ch->enabled == SV_FALSE) {
            continue;
        }

        pin_map = sv_bsp_lcd_cfg_get_pin_map(lcd_ch->config.interface);
        if (pin_map == SV_NULL) {
            continue;
        }

        for (j = 0U; j < pin_map->pin_count; j++) {
            sv_hal_gpio_config_t gpio_cfg = {
                .gpio_pin            = pin_map->pins[j].gpio_pin,
                .gpio_mode           = SV_GPIO_MODE_ALTERNATE,
                .gpio_pull           = pin_map->pins[j].pull,
                .gpio_level          = SV_GPIO_LEVEL_LOW,
                .gpio_out_type       = SV_GPIO_OUT_TYPE_PP,
                .gpio_alternate_func = pin_map->pins[j].alt_func,
            };
            gpio_ret = hal_gpio_init(&gpio_cfg);
            if (gpio_ret != SV_IO_IN_OK) {
                return SV_LCD_ERROR_HARDWARE;
            }
        }
    }
#if 1
    /* ==================================================================
     * 步骤①b: 视频管脚初始化
     * 遍历视频通道表，按 video_ch 查视频引脚映射表并逐引脚 hal_gpio_init()
     * ================================================================== */
    for (i = 0U; i < lcd_cfg->video_table.count; i++) {
        const sv_lcd_video_ch_cfg_t         *video_ch = &lcd_cfg->video_table.channels[i];
        const sv_bsp_lcd_video_pin_map_t    *pin_map  = SV_NULL;

        if (video_ch->enabled == SV_FALSE) {
            continue;
        }

        pin_map = sv_bsp_lcd_cfg_get_video_pin_map((sv_uint8_t)video_ch->channel);
        if (pin_map == SV_NULL) {
            continue;
        }

        for (j = 0U; j < pin_map->pin_count; j++) {
            sv_hal_gpio_config_t gpio_cfg = {
                .gpio_pin            = pin_map->pins[j].gpio_pin,
                .gpio_mode           = SV_GPIO_MODE_ALTERNATE,
                .gpio_pull           = pin_map->pins[j].pull,
                .gpio_level          = SV_GPIO_LEVEL_LOW,
                .gpio_out_type       = SV_GPIO_OUT_TYPE_PP,
                .gpio_alternate_func = pin_map->pins[j].alt_func,
            };
            gpio_ret = hal_gpio_init(&gpio_cfg);
            if (gpio_ret != SV_IO_IN_OK) {
                return SV_LCD_ERROR_HARDWARE;
            }
        }
    }
#endif
#endif /* !SV_USE_SDK_LCD_CONFIG */
    /* ==================================================================
     * 步骤②: HAL 层 LCD 初始化
     * ================================================================== */
    {
        sv_hal_lcd_config_t hal_cfg = {
            .lcd_table   = lcd_cfg->lcd_table,
            .ui_table    = lcd_cfg->ui_table,
            .video_table = lcd_cfg->video_table,
        };
        ret = hal_lcd_init(&hal_cfg);
        if (ret != SV_LCD_OK) {
            return SV_LCD_ERROR_HARDWARE;
        }
    }

#if !SV_USE_SDK_LCD_CONFIG
    /* ==================================================================
     * 步骤③: 解码器初始化
     * 遍历 lcd_cfg 中已使能的视频通道，按解码器类型调用对应初始化函数
     * ================================================================== */
    {
        const sv_bsp_lcd_board_cfg_t *board_cfg = sv_bsp_lcd_get_board_cfg();

        for (i = 0U; i < lcd_cfg->video_table.count; i++) {
            if (lcd_cfg->video_table.channels[i].enabled == SV_FALSE) {
                continue;
            }

            const sv_bsp_lcd_video_hw_ch_cfg_t *ch_cfg = &board_cfg->channels[i];

            switch (ch_cfg->decoder) {
            case SV_VIDEO_DECODER_TP2860:
            {
                sv_tp2860_init_cfg_t tp2860_cfg = {
                    .write_fn         = hal_i2c_write,
                    .read_fn          = hal_i2c_read,
                    /* 器件地址直取板级宏(不入配置结构体): 通道0=CH1 / 通道1=CH2 */
                    .dev_addr         = (i == 0U) ? (sv_uint8_t)SV_LCD_DECODER_CH1_ADDR_CFG
                                                  : (sv_uint8_t)SV_LCD_DECODER_CH2_ADDR_CFG,
                    .physical_channel = ch_cfg->bus_cfg.i2c.physical_channel,
                };

                /* 步骤③a: 解码器通信总线初始化 (协议库不初始化外设, 由 BSP 负责;
                   解码器引脚已在步骤①b 配置; I2C 通道初始化幂等) */
                if (ch_cfg->comm == SV_LCD_DECODER_COMM_I2C) {
                    if (hal_i2c_channel_init(&ch_cfg->bus_cfg.i2c) != SV_I2C_OK) {
                        return SV_LCD_ERROR_HARDWARE;
                    }
                }

                /* 步骤③b: 解码器协议库初始化 (注入 HAL I2C 读写回调) */
                ret = sv_tp2860_lib_init(i, &tp2860_cfg);
                if (ret != SV_LCD_OK) {
                    return SV_LCD_ERROR_HARDWARE;
                }
                break;
            }
            case SV_VIDEO_DECODER_NONE:
            default:
                break;
            }
        }
    }

#endif /* !SV_USE_SDK_LCD_CONFIG */

    s_lcd_initialized = SV_TRUE;
    return SV_LCD_OK;
}

/**
 * @brief 反初始化LCD模块
 * @retval SV_LCD_OK 成功
 * @retval SV_LCD_ERROR_NOT_INITIALIZED 未初始化
 */
sv_lcd_err_t sv_bsp_lcd_deinit(void)
{
    if (s_lcd_initialized == SV_FALSE) {
        return SV_LCD_ERROR_NOT_INITIALIZED;
    }

    s_lcd_initialized = SV_FALSE;
    return hal_lcd_deinit();
}

/**
 * @brief 打开LCD显示
 */
sv_lcd_err_t sv_bsp_lcd_open(sv_uint8_t lcd_ch)
{
    if (s_lcd_initialized == SV_FALSE) {
        return SV_LCD_ERROR_NOT_INITIALIZED;
    }

    if (lcd_ch >= SV_LCD_CH_MAX) {
        return SV_LCD_ERROR_PARAM;
    }

    return hal_lcd_open(lcd_ch);
}

/**
 * @brief 关闭LCD显示
 */
sv_lcd_err_t sv_bsp_lcd_close(sv_uint8_t lcd_ch)
{
    if (s_lcd_initialized == SV_FALSE) {
        return SV_LCD_ERROR_NOT_INITIALIZED;
    }

    if (lcd_ch >= SV_LCD_CH_MAX) {
        return SV_LCD_ERROR_PARAM;
    }

    return hal_lcd_close(lcd_ch);
}

/**
 * @brief 打开UI
 */
sv_lcd_err_t sv_bsp_lcd_ui_open(sv_lcd_ui_ch_t ui_ch)
{
    if (s_lcd_initialized == SV_FALSE) {
        return SV_LCD_ERROR_NOT_INITIALIZED;
    }

    if (ui_ch >= SV_LCD_UI_CH_COUNT) {
        return SV_LCD_ERROR_PARAM;
    }

    return hal_lcd_ui_open(ui_ch);
}

/**
 * @brief 关闭UI
 */
sv_lcd_err_t sv_bsp_lcd_ui_close(sv_lcd_ui_ch_t ui_ch)
{
    if (s_lcd_initialized == SV_FALSE) {
        return SV_LCD_ERROR_NOT_INITIALIZED;
    }

    if (ui_ch >= SV_LCD_UI_CH_COUNT) {
        return SV_LCD_ERROR_PARAM;
    }

    return hal_lcd_ui_close(ui_ch);
}

/**
 * @brief 打开视频
 */
sv_lcd_err_t sv_bsp_lcd_video_open(sv_lcd_video_ch_t video_ch)
{
    if (s_lcd_initialized == SV_FALSE) {
        return SV_LCD_ERROR_NOT_INITIALIZED;
    }

    if (video_ch >= SV_LCD_VIDEO_CH_MAX) {
        return SV_LCD_ERROR_PARAM;
    }

    return hal_lcd_video_open(video_ch);
}

/**
 * @brief 关闭视频
 */
sv_lcd_err_t sv_bsp_lcd_video_close(sv_lcd_video_ch_t video_ch)
{
    if (s_lcd_initialized == SV_FALSE) {
        return SV_LCD_ERROR_NOT_INITIALIZED;
    }

    if (video_ch >= SV_LCD_VIDEO_CH_MAX) {
        return SV_LCD_ERROR_PARAM;
    }

    return hal_lcd_video_close(video_ch);
}
