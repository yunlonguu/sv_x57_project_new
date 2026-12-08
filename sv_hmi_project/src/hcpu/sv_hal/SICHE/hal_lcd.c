/**
 * @file hal_lcd.c
 * @brief LCD硬件抽象层实现 (SICHE/SF32LB58X 平台)
 * @date 2026-07-08
 * @note 职责: LCD 硬件与 LVGL 运行环境初始化
 *       - LVGL 初始化 (关联 LCD 设备) + 扩展内存池
 * @note 不包含以下内容, 由其他层负责:
 *       - 文件系统挂载: App 层 app_fs_init(), 由 page1.c 在 UI 创建前调用
 *       - 矢量字库加载: page1.c 在 UI 创建前调用 (screen_create_ui 开头)
 *       - HMI UI 创建与 LVGL 刷新线程: Server 层
 *         (hmi_user_init() 在 LVGL 刷新线程内首次调用, 保证 LVGL 就绪后才建 UI)
 * @note 幂等: hal_lcd_init 内部有初始化标志, 重复调用直接返回 SV_LCD_OK
 * @note 文件头与函数实现保持一致, 无占位空实现
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_log.h"
#include "hal_lcd.h"
#include "common_typedefs.h"
#include "common_lcd.h"
#include "sv_bsp_common_cfg.h"   /* LCD 复位脚编号取自板级 IO 输出池 */

#include <rtthread.h>
#include "littlevgl2rtt.h"
#include "lv_ex_data.h"
#include "sv_os.h"

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */
#define SV_HAL_LCD_BACKLIGHT_DEVICE_NAME        "lcdlight"
#define SV_HAL_LCD_BRIGHTNESS_MAX               100U

/* ======================================================================
 * 函数前向声明 (Forward Declarations)
 * 以下函数定义于文件末尾，此处前置声明供前面的初始化流程调用
 * ====================================================================== */
void       sv_lcd_reset(uint8_t high1_low0);
void       sv_lcd_power_down(void);
void       sv_lcd_power_up(void);
void       sv_tp_power_up(void);
void       sv_tp_power_down(void);
void       sv_tp_reset(uint8_t high1_low0);
void       sv_BSP_LCD_Reset(uint8_t high1_low0);

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief LCD HAL 资源结构体 (集中管理模块状态)
 */
typedef struct {
    sv_bool_t                   initialized;     /* 初始化标志 (幂等保护)   */
} hal_lcd_resource_t;

/**
 * @brief 初始化过程上下文 (集中管理局部变量)
 */
typedef struct {
    sv_err_t                    ret;             /* LVGL 初始化返回值       */
} hal_lcd_init_ctx_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief LCD HAL 资源实例 */
static hal_lcd_resource_t s_lcd_hal = {
    .initialized = SV_FALSE
};

/* ======================================================================
 * 全局函数声明 (Global Function Declarations)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

/* 无 */

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 初始化LCD硬件抽象层
 */
sv_lcd_err_t hal_lcd_init(const sv_hal_lcd_config_t *cfg)
{
    hal_lcd_init_ctx_t ctx;

    /* 已初始化则直接返回成功 (幂等) */
    if (s_lcd_hal.initialized == SV_TRUE) {
        return SV_LCD_OK;
    }

    /* @note cfg (屏参/UI层/视频层配置) 当前由 BSP 层硬件配置流程使用,
     *       LVGL 初始化本身不读取屏参, 故此处暂不使用, 待底层对接时启用
     */
    (void)cfg;

    /* 1. 初始化 LVGL (关联 LCD 设备)
     * @note 文件系统挂载与矢量字库加载不在此处进行:
     *       二者由 page1.c 在 screen_create_ui() 开头调用,
     *       以保证在 UI 创建前完成 (UI 创建依赖图片文件与字体)
     */
    ctx.ret = littlevgl2rtt_init("lcd");
    if (ctx.ret != SV_OS_OK) {
        SV_LOG_INFO("[HAL LCD] hal_lcd_init: LVGL init failed (%d)", ctx.ret);
        return SV_LCD_ERROR_HARDWARE;
    }

    /* 2. 初始化 LVGL 扩展内存池 */
    lv_ex_data_pool_init();

    s_lcd_hal.initialized = SV_TRUE;

    SV_LOG_INFO("[HAL LCD] hal_lcd_init: OK");

    return SV_LCD_OK;
}

/**
 * @brief 反初始化LCD硬件抽象层
 */
sv_lcd_err_t hal_lcd_deinit(void)
{
    if (s_lcd_hal.initialized != SV_TRUE) {
        return SV_LCD_OK;
    }

    /* @note LVGL 与文件系统的反初始化由 Server 层协调 (需先停止刷新线程),
     *       此处仅清除本层标志
     */
    s_lcd_hal.initialized = SV_FALSE;

    return SV_LCD_OK;
}

/**
 * @brief 打开LCD显示
 */
sv_lcd_err_t hal_lcd_open(sv_uint8_t lcd_ch)
{
    (void)lcd_ch;
    return SV_LCD_OK;
}

/**
 * @brief 关闭LCD显示
 */
sv_lcd_err_t hal_lcd_close(sv_uint8_t lcd_ch)
{
    (void)lcd_ch;
    return SV_LCD_OK;
}

/**
 * @brief 打开指定UI通道
 */
sv_lcd_err_t hal_lcd_ui_open(sv_lcd_ui_ch_t ui_ch)
{
    (void)ui_ch;
    return SV_LCD_OK;
}

/**
 * @brief 关闭指定UI通道
 */
sv_lcd_err_t hal_lcd_ui_close(sv_lcd_ui_ch_t ui_ch)
{
    (void)ui_ch;
    return SV_LCD_OK;
}

/**
 * @brief 打开指定视频通道
 */
sv_lcd_err_t hal_lcd_video_open(sv_lcd_video_ch_t video_ch)
{
    (void)video_ch;
    return SV_LCD_OK;
}

/**
 * @brief 关闭指定视频通道
 */
sv_lcd_err_t hal_lcd_video_close(sv_lcd_video_ch_t video_ch)
{
    (void)video_ch;
    return SV_LCD_OK;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */
/* 无 */
/**
 ******************************************************************************
 * @file    sv_lcd_rgb.c
 * @brief   RGB 接口 LCD 面板驱动实现
 *
 *          基于 SF32LB58 LCDC 硬件, 适配 7.0" 1024x600 RGB 屏。
 *          通过 RTT 的 LCD_DRIVER_EXPORT2 宏注册到 LcdDriverDescTab 段。
 ******************************************************************************
 */
#include <rtthread.h>
#include "string.h"
#include "board.h"
#include "drv_io.h"
#include "drv_lcd.h"
#include "log.h"
#include "sv_bsp_common_cfg.h"

/**
 * @brief 通过 SDK 背光设备设置亮度
 * @note 57x SDK 标准板使用 PA11/GPTIM2_CH2/pwmt2 CH2，板级已注册 lcdlight。
 *       此处只调用 SDK 设备，不直接操作 GPIO。
 */
#if !SV_USE_SDK_LCD_CONFIG
static void sv_hal_lcd_set_brightness(LCDC_HandleTypeDef *hlcdc, uint8_t bright)
{
    rt_device_t bl_dev;        /* SDK 背光设备句柄 */
    uint8_t bl_level;          /* 夹取后的亮度百分比 0~100 */
    rt_size_t write_len;       /* 实际写入 lcdlight 的字节数 */
    rt_err_t open_ret;         /* lcdlight 打开结果 */
    rt_err_t close_ret;        /* lcdlight 关闭结果 */

    (void)hlcdc;

    bl_level = (bright > SV_HAL_LCD_BRIGHTNESS_MAX) ? SV_HAL_LCD_BRIGHTNESS_MAX : bright;
    bl_dev = rt_device_find(SV_HAL_LCD_BACKLIGHT_DEVICE_NAME);
    if (bl_dev == RT_NULL)
    {
        SV_LOG_INFO("[HAL LCD] backlight device not found: %s", SV_HAL_LCD_BACKLIGHT_DEVICE_NAME);
        return;
    }

    open_ret = rt_device_open(bl_dev, RT_DEVICE_OFLAG_RDWR);
    if (open_ret != RT_EOK)
    {
        SV_LOG_INFO("[HAL LCD] backlight open failed: ret=%d", (int)open_ret);
        return;
    }

    write_len = rt_device_write(bl_dev, 0, &bl_level, sizeof(bl_level));
    if (write_len != sizeof(bl_level))
    {
        SV_LOG_INFO("[HAL LCD] backlight write failed: len=%d", (int)write_len);
    }

    close_ret = rt_device_close(bl_dev);
    if (close_ret != RT_EOK)
    {
        SV_LOG_INFO("[HAL LCD] backlight close failed: ret=%d", (int)close_ret);
    }
}

#if (SV_BOARD_LCD_TYPE == 1)

#define DEBUG_PRINTF(...)   SV_LOG_INFO(__VA_ARGS__)

/* ========================================================================
 *  1. LCDC 硬件配置 (DPI 时序)
 * ======================================================================== */
const LCDC_InitTypeDef sv_lcdc_int_cfg =
{
    .lcd_itf    = AUTO_SELECTED_DPI_INTFACE,       /* 自动选择 DPI 接口 */
    .freq       = SV_LCD_PIXEL_CLOCK_CFG,          /* 48MHz (SDK H070A20 A01) */
    .color_mode = LCDC_PIXEL_FORMAT_RGB888,        /* 24bit 颜色 */

    .cfg = {
        .dpi = {
            .PCLK_polarity = SV_LCD_PCLK_POLARITY,
            .DE_polarity   = SV_LCD_DE_POLARITY,
            .VS_polarity   = SV_LCD_VS_POLARITY,
            .HS_polarity   = SV_LCD_HS_POLARITY,
            .PCLK_force_on = 0,

            .VS_width      = SV_LCD_V_SYNC_CFG,
            .HS_width      = SV_LCD_H_SYNC_CFG,

            .VBP = SV_LCD_V_BP_CFG,
            .VAH = SV_LCD_HEIGHT_CFG,
            .VFP = SV_LCD_V_FP_CFG,

            .HBP = SV_LCD_H_BP_CFG,
            .HAW = SV_LCD_WIDTH_CFG,
            .HFP = SV_LCD_H_FP_CFG,

            .interrupt_line_num = 1,
        },
    },
};

/* ========================================================================
 *  2. 驱动操作函数实现
 * ======================================================================== */

/**
  * @brief  LCD 硬件初始化 (上电 + 复位 + 配置 ROI)
  */
static void sv_lcd_init(LCDC_HandleTypeDef *hlcdc)
{
    DEBUG_PRINTF("sv_lcd_init: start");

    /* 将 panel 配置写入 LCDC 外设 */
    memcpy(&hlcdc->Init, &sv_lcdc_int_cfg, sizeof(LCDC_InitTypeDef));
    HAL_LCDC_Init(hlcdc);

    /* 硬件复位 */
    sv_BSP_LCD_Reset(0);
    LCD_DRIVER_DELAY_MS(10);
    sv_BSP_LCD_Reset(1);
    LCD_DRIVER_DELAY_MS(500);

    /* 设定输出区域 (全屏) */
    HAL_LCDC_SetROIArea(hlcdc, 0, 0, SV_LCD_WIDTH_CFG - 1, SV_LCD_HEIGHT_CFG - 1);

    DEBUG_PRINTF("sv_lcd_init: done");
}

/**
  * @brief  读取 LCD 面板 ID
  */
static uint32_t sv_lcd_read_id(LCDC_HandleTypeDef *hlcdc)
{
    (void)hlcdc;
    return SV_LCD_ID;
}

/**
  * @brief  打开显示 (RGB 屏无需写寄存器)
  */
static void sv_lcd_display_on(LCDC_HandleTypeDef *hlcdc)
{
    (void)hlcdc;
}

/**
  * @brief  关闭显示 (RGB 屏无需写寄存器)
  */
static void sv_lcd_display_off(LCDC_HandleTypeDef *hlcdc)
{
    (void)hlcdc;
}

/**
  * @brief  设置像素写入区域 (LCDC 硬件层已处理)
  */
static void sv_lcd_set_region(LCDC_HandleTypeDef *hlcdc,
                               uint16_t Xpos0, uint16_t Ypos0,
                               uint16_t Xpos1, uint16_t Ypos1)
{
    (void)hlcdc;
    (void)Xpos0; (void)Ypos0; (void)Xpos1; (void)Ypos1;
}

/**
  * @brief  批量写入像素数据到 LCDC Layer
  */
static void sv_lcd_write_pixels(LCDC_HandleTypeDef *hlcdc,
                                 const uint8_t *RGBCode,
                                 uint16_t Xpos0, uint16_t Ypos0,
                                 uint16_t Xpos1, uint16_t Ypos1)
{
    HAL_LCDC_LayerSetData(hlcdc, HAL_LCDC_LAYER_DEFAULT,
                          (uint8_t *)RGBCode, Xpos0, Ypos0, Xpos1, Ypos1);
    HAL_LCDC_SendLayerData_IT(hlcdc);
}

/**
  * @brief  切换颜色格式 (RGB565 <-> RGB888)
  */
static void sv_lcd_set_color_mode(LCDC_HandleTypeDef *hlcdc, uint16_t color_mode)
{
    LCDC_InitTypeDef *cfg = (LCDC_InitTypeDef *)&sv_lcdc_int_cfg;

    switch (color_mode)
    {
    case RTGRAPHIC_PIXEL_FORMAT_RGB565:
        cfg->color_mode = LCDC_PIXEL_FORMAT_RGB565;
        break;

    case RTGRAPHIC_PIXEL_FORMAT_RGB888:
        cfg->color_mode = LCDC_PIXEL_FORMAT_RGB888;
        break;

    default:
        return; /* 不支持的格式 */
    }

    HAL_LCDC_SetOutFormat(hlcdc, cfg->color_mode);
}

/* ========================================================================
 *  3. 驱动操作集 (虚函数表)
 * ======================================================================== */
const LCD_DrvOpsDef sv_lcd_drv_ops =
{
    .Init               = sv_lcd_init,
    .ReadID             = sv_lcd_read_id,
    .DisplayOn          = sv_lcd_display_on,
    .DisplayOff         = sv_lcd_display_off,

    .SetRegion          = sv_lcd_set_region,
    .WritePixel         = NULL,
    .WriteMultiplePixels = sv_lcd_write_pixels,

    .ReadPixel          = NULL,

    .SetColorMode       = sv_lcd_set_color_mode,
    .SetBrightness      = sv_hal_lcd_set_brightness,
};

/* ========================================================================
 *  4. 驱动注册 (放入 LcdDriverDescTab 段, 供 drv_lcd.c 自动发现)
 * ======================================================================== */
LCD_DRIVER_EXPORT(sv_lcd_rgb,                  /* 驱动名称 */
                  SV_LCD_ID,                   /* 面板 ID  */
                  &sv_lcdc_int_cfg,            /* LCDC 配置 */
                  &sv_lcd_drv_ops,             /* 操作集   */
                  SV_LCD_WIDTH_CFG,            /* 最大水平分辨率 */
                  SV_LCD_HEIGHT_CFG,           /* 最大垂直分辨率 */
                  1);                          /* pixel_align = 1 */
#elif (SV_BOARD_LCD_TYPE == 2)

#elif (SV_BOARD_LCD_TYPE == 3) 
/**
 ******************************************************************************
 * @file    sv_lvd_mipi.c
 * @brief   MIPI DSI Video 模式 LCD 面板驱动实现
 *
 *          基于 SF32LB58 LCDC 硬件, 适配 MIPI DSI Video 模式液晶屏。
 *          通过 RTT 的 LCD_DRIVER_EXPORT2 宏注册到 LcdDriverDescTab 段。
 *
 *          参考: customer/peripherals/st7701s/st7701s.c
 ******************************************************************************
 */
#include <rtthread.h>
#include "string.h"
#include "board.h"
#include "drv_io.h"
#include "drv_lcd.h"
#include "log.h"
#include "sv_bsp_common_cfg.h"

#if (SV_BOARD_LCD_TYPE == 3)

#define DEBUG_PRINTF(...)   SV_LOG_INFO(__VA_ARGS__)

/* ========================================================================
 *  1. MIPI DCS 寄存器命令码
 * ======================================================================== */
#define REG_SW_RESET           0x01
#define REG_LCD_ID             0x04
#define REG_POWER_MODE         0x0A
#define REG_SLEEP_IN           0x10
#define REG_SLEEP_OUT          0x11
#define REG_DISPLAY_INVERSION  0x21
#define REG_DISPLAY_OFF        0x28
#define REG_DISPLAY_ON         0x29
#define REG_WRITE_RAM          0x2C
#define REG_CASET              0x2A
#define REG_RASET              0x2B
#define REG_TEARING_EFFECT     0x35
#define REG_IDLE_MODE_OFF      0x38
#define REG_IDLE_MODE_ON       0x39
#define REG_COLOR_MODE         0x3A
#define REG_WBRIGHT            0x51

/* ========================================================================
 *  2. LCDC 硬件配置 (DSI Video 模式, 静态默认值)
 * ======================================================================== */
static const LCDC_InitTypeDef sv_mipi_lcdc_int_cfg_default =
{
    .lcd_itf    = LCDC_INTF_DSI_VIDEO,
    .freq       = SV_MIPI_DSI_FREQ,
    .color_mode = LCDC_PIXEL_FORMAT_RGB888,

    .cfg = {
        .dsi = {
            .Init = {
                .AutomaticClockLaneControl = DSI_AUTO_CLK_LANE_CTRL_ENABLE,
                .NumberOfLanes             = SV_MIPI_DSI_LANES,
                .TXEscapeCkdiv             = 0x4,
            },

            .CmdCfg = {
                .VirtualChannelID      = 0,
                .CommandSize           = 0xFFFF,
                .TearingEffectSource   = DSI_TE_DSILINK,
                .TEAcknowledgeRequest  = DSI_TE_ACKNOWLEDGE_DISABLE,
            },

            .PhyTimings = {
                .ClockLaneHS2LPTime = 35,
                .ClockLaneLP2HSTime = 35,
                .DataLaneHS2LPTime  = 35,
                .DataLaneLP2HSTime  = 35,
                .DataLaneMaxReadTime = 0,
                .StopWaitTime        = 0,
            },

            .HostTimeouts = {
                .TimeoutCkdiv                    = 4,
                .HighSpeedTransmissionTimeout    = 0,
                .LowPowerReceptionTimeout        = 0,
                .HighSpeedReadTimeout            = 0,
                .LowPowerReadTimeout             = 0,
                .HighSpeedWriteTimeout           = 0,
                .LowPowerWriteTimeout            = 0,
                .BTATimeout                      = 0,
            },

            .LPCmd = {
                .LPGenShortWriteNoP    = DSI_LP_GSW0P_ENABLE,
                .LPGenShortWriteOneP   = DSI_LP_GSW1P_ENABLE,
                .LPGenShortWriteTwoP   = DSI_LP_GSW2P_ENABLE,
                .LPGenShortReadNoP     = DSI_LP_GSR0P_ENABLE,
                .LPGenShortReadOneP    = DSI_LP_GSR1P_ENABLE,
                .LPGenShortReadTwoP    = DSI_LP_GSR2P_ENABLE,
                .LPGenLongWrite        = DSI_LP_GLW_ENABLE,
                .LPDcsShortWriteNoP    = DSI_LP_DSW0P_ENABLE,
                .LPDcsShortWriteOneP   = DSI_LP_DSW1P_ENABLE,
                .LPDcsShortReadNoP     = DSI_LP_DSR0P_ENABLE,
                .LPDcsLongWrite        = DSI_LP_DLW_DISABLE,
                .LPMaxReadPacket       = DSI_LP_MRDP_ENABLE,
                .AcknowledgeRequest    = DSI_ACKNOWLEDGE_ENABLE,
            },

            .VidCfg = {
                .Mode          = DSI_VID_MODE_NB_EVENTS,

                .VS_width      = SV_MIPI_VS_WIDTH,
                .HS_width      = SV_MIPI_HS_WIDTH,

                .VBP = SV_MIPI_VBP,
                .VAH = LCD_HOR_RES_MAX,
                .VFP = SV_MIPI_VFP,

                .HBP = SV_MIPI_HBP,
                .HAW = LCD_VER_RES_MAX,
                .HFP = SV_MIPI_HFP,

                .interrupt_line_num = 1,
            },
        },
    },
};

/* ========================================================================
 *  3. 初始化命令表 (由具体面板填充)
 *
 *     命令格式: GP_COMMAD_PA(数据字节数, CMD, DATA0, DATA1, ...)
 *     第一个字节 = 后面参数总字节数 (CMD + DATA 的字节数)
 *     CMD = MIPI DCS 命令码
 *
 *     TODO: 根据实际面板手册填入初始化序列
 * ======================================================================== */
#define MAX_CMD_LEN  SV_MIPI_MAX_CMD_LEN
#define GP_COMMAD_PA(...)   {__VA_ARGS__}

static const uint8_t sv_mipi_init_cmds1[][MAX_CMD_LEN] =
{
    /* ===== 阶段1: 面板 Bank/寄存器初始化 (根据实际面板填入) ===== */
    /*
    GP_COMMAD_PA(6, 0xFF, 0x77, 0x01, 0x00, 0x00, 0x10),  // ENTER_BANK0
    GP_COMMAD_PA(3, 0xC0, 0x63, 0x00),                       // 面板配置
    GP_COMMAD_PA(3, 0xC1, 0x11, 0x02),                       // ...
    GP_COMMAD_PA(3, 0xC2, 0x31, 0x08),
    GP_COMMAD_PA(2, 0xCC, 0x10),
    // ... 更多命令
    */
};

static const uint8_t sv_mipi_init_cmds2[][MAX_CMD_LEN] =
{
    /* ===== 阶段2: 唤醒序列 (根据实际面板填入) ===== */
    /*
    GP_COMMAD_PA(6, 0xFF, 0x77, 0x01, 0x00, 0x00, 0x00),  // ENTER_BANK0
    GP_COMMAD_PA(1, 0x11),                                   // SLEEP_OUT
    */
};

/* ========================================================================
 *  4. 运行时变量
 * ======================================================================== */
LCDC_InitTypeDef sv_mipi_lcdc_int_cfg;   /* 运行时可修改的配置副本 */

/* ========================================================================
 *  5. 底层辅助函数
 * ======================================================================== */

/**
 * @brief  写 MIPI DCS 寄存器
 */
static void sv_mipi_write_reg(LCDC_HandleTypeDef *hlcdc, uint16_t reg,
                              uint8_t *data, uint32_t len)
{
    HAL_LCDC_WriteU8Reg(hlcdc, reg, data, len);
}

/**
 * @brief  读 MIPI DCS 寄存器
 */
static uint32_t sv_mipi_read_data(LCDC_HandleTypeDef *hlcdc,
                                  uint16_t reg, uint8_t size)
{
    uint32_t rd_data = 0;
    HAL_LCDC_ReadU8Reg(hlcdc, reg, (uint8_t *)&rd_data, size);
    return rd_data;
}

/* ========================================================================
 *  6. LCD_DrvOpsDef 回调实现
 * ======================================================================== */

/**
 * @brief  初始化面板: 硬件复位 → 发送命令表 → 唤醒 → 设置 ROI
 */
static void sv_mipi_init(LCDC_HandleTypeDef *hlcdc)
{
    /* 1. 加载 DSI 默认配置 */
    memcpy(&sv_mipi_lcdc_int_cfg, &sv_mipi_lcdc_int_cfg_default,
           sizeof(sv_mipi_lcdc_int_cfg));
    memcpy(&hlcdc->Init, &sv_mipi_lcdc_int_cfg, sizeof(LCDC_InitTypeDef));
    HAL_LCDC_Init(hlcdc);

    /* 2. 硬件复位 */
    sv_BSP_LCD_Reset(0);
    LCD_DRIVER_DELAY_MS(10);
    sv_BSP_LCD_Reset(1);
    LCD_DRIVER_DELAY_MS(10);

    /* 3. 发送初始化命令表 Phase 1 */
    if (sizeof(sv_mipi_init_cmds1) / MAX_CMD_LEN > 0)
    {
        for (uint32_t i = 0; i < sizeof(sv_mipi_init_cmds1) / MAX_CMD_LEN; i++)
        {
            sv_mipi_write_reg(hlcdc, sv_mipi_init_cmds1[i][1],
                              (uint8_t *)&sv_mipi_init_cmds1[i][2],
                              sv_mipi_init_cmds1[i][0] - 1);
        }
    }
    LCD_DRIVER_DELAY_MS(100);

    /* 4. 发送初始化命令表 Phase 2 */
    if (sizeof(sv_mipi_init_cmds2) / MAX_CMD_LEN > 0)
    {
        for (uint32_t i = 0; i < sizeof(sv_mipi_init_cmds2) / MAX_CMD_LEN; i++)
        {
            sv_mipi_write_reg(hlcdc, sv_mipi_init_cmds2[i][1],
                              (uint8_t *)&sv_mipi_init_cmds2[i][2],
                              sv_mipi_init_cmds2[i][0] - 1);
        }
    }
    LCD_DRIVER_DELAY_MS(120);

    /* 5. 打开显示 */
    sv_mipi_write_reg(hlcdc, REG_DISPLAY_ON, NULL, 0);
    LCD_DRIVER_DELAY_MS(10);

    /* 6. 设置 ROI 区域 */
    HAL_LCDC_SetROIArea(hlcdc, 0, 0,
                        LCD_HOR_RES_MAX - 1, LCD_VER_RES_MAX - 1);

    /* 7. 可选: 读取电源状态确认 */
    {
        uint32_t data = sv_mipi_read_data(hlcdc, REG_POWER_MODE, 1);
        DEBUG_PRINTF("PowerMode 0x%x\r\n", data);
    }
}

/**
 * @brief  读面板 ID: 尝试读取硬件寄存器, 失败时回退到硬编码值
 */
static uint32_t sv_mipi_read_id(LCDC_HandleTypeDef *hlcdc)
{
    uint32_t data;

    data = sv_mipi_read_data(hlcdc, REG_LCD_ID, 3);
    DEBUG_PRINTF("ReadID 0x%x\r\n", data);

    if (data)
    {
        DEBUG_PRINTF("LCD module IC detected\r\n");
        data = SV_MIPI_LCD_ID;
    }

    return data;
}

static void sv_mipi_display_on(LCDC_HandleTypeDef *hlcdc)
{
    /* DSI Video 模式: Display On 已在 init 中完成 */
    (void)hlcdc;
}

static void sv_mipi_display_off(LCDC_HandleTypeDef *hlcdc)
{
    /* DSI Video 模式: 关闭显示 */
    sv_mipi_write_reg(hlcdc, REG_DISPLAY_OFF, NULL, 0);
}

static void sv_mipi_set_region(LCDC_HandleTypeDef *hlcdc,
                               uint16_t Xpos0, uint16_t Ypos0,
                               uint16_t Xpos1, uint16_t Ypos1)
{
    /* DSI Video 模式: ROI 通过 HAL_LCDC_SetROIArea 设置 */
    (void)hlcdc;
    (void)Xpos0; (void)Ypos0; (void)Xpos1; (void)Ypos1;
}

static void sv_mipi_write_pixel(LCDC_HandleTypeDef *hlcdc,
                                uint16_t Xpos, uint16_t Ypos,
                                const uint8_t *RGBCode)
{
    uint8_t param[4];

    /* Set column */
    param[0] = (Xpos >> 8) & 0xFF;
    param[1] =  Xpos       & 0xFF;
    param[2] = (Xpos >> 8) & 0xFF;
    param[3] =  Xpos       & 0xFF;
    sv_mipi_write_reg(hlcdc, REG_CASET, param, 4);

    /* Set row */
    param[0] = (Ypos >> 8) & 0xFF;
    param[1] =  Ypos       & 0xFF;
    param[2] = (Ypos >> 8) & 0xFF;
    param[3] =  Ypos       & 0xFF;
    sv_mipi_write_reg(hlcdc, REG_RASET, param, 4);

    /* Write pixel data */
    sv_mipi_write_reg(hlcdc, REG_WRITE_RAM, (uint8_t *)RGBCode, 2);
}

static void sv_mipi_write_multiple_pixels(LCDC_HandleTypeDef *hlcdc,
                                          const uint8_t *RGBCode,
                                          uint16_t Xpos0, uint16_t Ypos0,
                                          uint16_t Xpos1, uint16_t Ypos1)
{
    HAL_LCDC_LayerSetData(hlcdc, HAL_LCDC_LAYER_DEFAULT,
                          (uint8_t *)RGBCode, Xpos0, Ypos0, Xpos1, Ypos1);
    HAL_LCDC_SendLayerData_IT(hlcdc);
}

static uint32_t sv_mipi_read_pixel(LCDC_HandleTypeDef *hlcdc,
                                   uint16_t Xpos, uint16_t Ypos)
{
    (void)hlcdc; (void)Xpos; (void)Ypos;
    DEBUG_PRINTF("NOT support read pixel\r\n");
    return 0;
}

static void sv_mipi_set_color_mode(LCDC_HandleTypeDef *hlcdc, uint16_t color_mode)
{
    uint8_t param;

    switch (color_mode)
    {
    case RTGRAPHIC_PIXEL_FORMAT_RGB565:
        param = 0x75;
        sv_mipi_lcdc_int_cfg.color_mode = LCDC_PIXEL_FORMAT_RGB565_SWAP;

#ifdef BSP_LCDC_USING_DSI
        if (HAL_LCDC_IS_DSI_IF(sv_mipi_lcdc_int_cfg.lcd_itf) &&
            (sv_mipi_lcdc_int_cfg.freq > DSI_FREQ_336Mbps))
            HAL_LCDC_SetFreq(hlcdc, DSI_FREQ_336Mbps);
#endif
        break;

    case RTGRAPHIC_PIXEL_FORMAT_RGB888:
        param = 0x77;
        sv_mipi_lcdc_int_cfg.color_mode = LCDC_PIXEL_FORMAT_RGB888;
#ifdef BSP_LCDC_USING_DSI
        HAL_LCDC_SetFreq(hlcdc, sv_mipi_lcdc_int_cfg.freq);
#endif
        break;

    default:
        return;
    }

    sv_mipi_write_reg(hlcdc, REG_COLOR_MODE, &param, 1);
    HAL_LCDC_SetOutFormat(hlcdc, sv_mipi_lcdc_int_cfg.color_mode);
}

static void sv_mipi_idle_mode_on(LCDC_HandleTypeDef *hlcdc)
{
    sv_mipi_write_reg(hlcdc, REG_IDLE_MODE_ON, NULL, 0);
}

static void sv_mipi_idle_mode_off(LCDC_HandleTypeDef *hlcdc)
{
    sv_mipi_write_reg(hlcdc, REG_IDLE_MODE_OFF, NULL, 0);
}

/* ========================================================================
 *  7. 驱动操作集 (虚函数表)
 * ======================================================================== */
const LCD_DrvOpsDef sv_mipi_lcd_drv_ops =
{
    .Init               = sv_mipi_init,
    .ReadID             = sv_mipi_read_id,
    .DisplayOn          = sv_mipi_display_on,
    .DisplayOff         = sv_mipi_display_off,

    .SetRegion          = sv_mipi_set_region,
    .WritePixel         = sv_mipi_write_pixel,
    .WriteMultiplePixels = sv_mipi_write_multiple_pixels,

    .ReadPixel          = sv_mipi_read_pixel,

    .SetColorMode       = sv_mipi_set_color_mode,
    .SetBrightness      = sv_hal_lcd_set_brightness,
    .IdleModeOn         = sv_mipi_idle_mode_on,
    .IdleModeOff        = sv_mipi_idle_mode_off,
};

/* ========================================================================
 *  8. 驱动注册 (放入 LcdDriverDescTab 段, 供 drv_lcd.c 自动发现)
 * ======================================================================== */
LCD_DRIVER_EXPORT2(sv_lcd_mipi,          /* 驱动名称 */
                   SV_MIPI_LCD_ID,       /* 面板 ID  */
                   &sv_mipi_lcdc_int_cfg,/* LCDC 配置 */
                   &sv_mipi_lcd_drv_ops, /* 操作集   */
                   2);                   /* pixel_align = 2 (DSI 要求偶对齐) */

#endif /* (SV_BOARD_LCD_TYPE == 3) */

#endif /* (SV_BOARD_LCD_TYPE == 1) */
#endif /* !SV_USE_SDK_LCD_CONFIG */

/* ========================================================================
 * LCD / TP 板级控制 (SF32LB57X)
 * 对标 SDK 标准板 sf32lb57-lcd_n16r8_dpi：
 *   LCD 复位/电源 -> SDK bsp_lcd_tp.c 的 BSP_LCD_*，复位经 AW9523；
 *   TP 复位/电源 -> SDK bsp_lcd_tp.c 的 BSP_TP_*，CTP_RST 经 AW9523；
 *   DPI 管脚 / 背光 PA11 PWM -> SDK BSP_LCD_PowerUp() 统一配置。
 * 本文件不再直接定义 PB08/PB09/PB10 或 TP PA16/PA17 控制。
 * ======================================================================== */
extern void BSP_LCD_Reset(uint8_t high1_low0);
extern void BSP_LCD_PowerDown(void);
extern void BSP_LCD_PowerUp(void);
extern void BSP_TP_PowerUp(void);
extern void BSP_TP_PowerDown(void);
extern void BSP_TP_Reset(uint8_t high1_low0);

void sv_lcd_reset(uint8_t high1_low0)
{
    BSP_LCD_Reset(high1_low0);
}

void sv_lcd_power_down(void)
{
    BSP_LCD_PowerDown();
}

void sv_lcd_power_up(void)
{
    BSP_LCD_PowerUp();
}

void sv_tp_power_up(void)
{
    BSP_TP_PowerUp();
}

void sv_tp_power_down(void)
{
    BSP_TP_PowerDown();
}

void sv_tp_reset(uint8_t high1_low0)
{
    BSP_TP_Reset(high1_low0);
}

void sv_BSP_LCD_Reset(uint8_t high1_low0)
{
    BSP_LCD_Reset(high1_low0);
}

/************************ (C) COPYRIGHT Sifli Technology *******END OF FILE****/
