/**
 * @file sv_server_lcd.c
 * @brief LCD服务层实现 (调用BSP层完成LCD显示管理)
 * @date 2026-07-08
 * @note 职责: 串联 BSP 初始化 → HMI UI 创建 → LVGL 刷新线程启动
 * @note hmi_user_init() 在 LVGL 刷新线程内首次调用, 保证 LVGL 就绪后才创建 UI,
 *       避免在 LVGL 尚未初始化完成时构建界面导致异常
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_server_lcd.h"
#include "sv_bsp_lcd.h"
#include "common_typedefs.h"
#include "common_log.h"
#include "hmi_user.h"
#include "sv_os.h"
#include "lvgl.h"
#include <rtthread.h>

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief LCD 服务层资源结构体 (集中管理模块状态)
 */
typedef struct {
    sv_bool_t       initialized;     /* 初始化标志 (幂等保护)   */
    sv_thread_t     lvgl_thread;     /* LVGL handler 线程句柄   */
} s_lcd_var_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief LCD 服务层资源实例 */
static s_lcd_var_t s_lcd_var = {
    .initialized = SV_FALSE,
    .lvgl_thread = { SV_OS_NULL }
};

/** @brief LVGL 线程每秒循环次数(FPS), 由 LVGL 线程统计, UI 层只读显示 */
volatile uint32_t g_lvgl_thread_fps = 0U;

/* ======================================================================
 * 全局函数声明 (Global Function Declarations)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

/**
 * @brief LVGL handler 线程入口: 创建 UI 并周期性刷新
 * @param[in] parameter 线程参数(未使用)
 * @note 进入循环前先调用 hmi_user_init() 创建 HMI UI 树,
 *       此时 BSP/HAL 已完成 LVGL 初始化, 可安全构建界面
 * @note 刷新周期由宏 SV_SERVER_LCD_REFRESH_PERIOD_MS 固定控制 (默认 25ms)
 */
static void sv_server_lcd_lvgl_thread_entry(void *parameter);

/**
 * @brief 创建并启动 LVGL handler 线程
 * @return SV_LCD_OK:成功, SV_LCD_ERROR_HARDWARE:线程创建失败
 */
static sv_lcd_err_t sv_server_lcd_start_lvgl_thread(void);

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 获取LCD模块默认配置
 * @return 默认配置指针, NULL表示获取失败
 * @note 从BSP层读取默认值并赋值到Server层结构体, 类型完全解耦
 * @warning 使用 static 局部缓冲区返回指针，非线程安全，仅限单线程调用
 */
const sv_server_lcd_default_cfg_t *sv_server_lcd_get_default_cfg(void)
{
    static sv_server_lcd_default_cfg_t s_cfg;
    const sv_bsp_lcd_default_cfg_t *bsp_cfg = sv_bsp_lcd_get_default_cfg();

    if (bsp_cfg == SV_NULL) {
        return SV_NULL;
    }

    /* 转换BSP层配置为Server层配置, 类型解耦 */
    s_cfg.lcd_table   = bsp_cfg->lcd_table;
    s_cfg.ui_table    = bsp_cfg->ui_table;
    s_cfg.video_table = bsp_cfg->video_table;

    return &s_cfg;
}

/**
 * @brief 服务层LCD模块初始化
 * @param cfg LCD配置指针 (输入)
 * @return SV_LCD_OK:成功, 其他:失败
 * @note 步骤: 参数校验→已初始化检查→转换配置→BSP初始化→创建LVGL刷新线程
 * @note 线程创建后在其中调用 hmi_user_init() 构建 UI (保证 LVGL 已就绪)
 * @note 幂等: 已初始化重复调用直接返回 SV_LCD_OK
 */
sv_lcd_err_t sv_server_lcd_init(const sv_server_lcd_default_cfg_t *cfg)
{
    sv_lcd_err_t ret;
    sv_bsp_lcd_default_cfg_t bsp_cfg;

    /* 参数校验 */
    if (cfg == SV_NULL) {
        return SV_LCD_ERROR_PARAM;
    }

    /* 已初始化检查 */
    if (s_lcd_var.initialized == SV_TRUE) {
        return SV_LCD_OK;
    }

    /* 转换Server层配置为BSP层配置 */
    bsp_cfg.lcd_table   = cfg->lcd_table;
    bsp_cfg.ui_table    = cfg->ui_table;
    bsp_cfg.video_table = cfg->video_table;

    /* 调用BSP层初始化 (管脚→HAL→解码器) */
    ret = sv_bsp_lcd_config(&bsp_cfg);
    if (ret != SV_LCD_OK) {
        SV_LOG_INFO("[SERVER LCD] init: bsp config failed (%d)", ret);
        return ret;
    }

    /* 创建 LVGL 刷新线程 (线程内创建 HMI UI) */
    ret = sv_server_lcd_start_lvgl_thread();
    if (ret != SV_LCD_OK) {
        SV_LOG_INFO("[SERVER LCD] init: start lvgl thread failed (%d)", ret);
        return ret;
    }

    s_lcd_var.initialized = SV_TRUE;

    SV_LOG_INFO("[SERVER LCD] init: OK");

    return SV_LCD_OK;
}

/**
 * @brief 服务层LCD模块反初始化
 * @return SV_LCD_OK:成功
 * @note 步骤: 未初始化检查→BSP反初始化→成功时清除标志
 */
sv_lcd_err_t sv_server_lcd_deinit(void)
{
    sv_lcd_err_t ret;

    if (s_lcd_var.initialized == SV_FALSE) {
        return SV_LCD_OK;
    }

    /* 调用BSP层反初始化 */
    ret = sv_bsp_lcd_deinit();

    /* 仅BSP层成功时清除初始化标志 */
    if (ret == SV_LCD_OK) {
        s_lcd_var.initialized = SV_FALSE;
    }

    return ret;
}

/**
 * @brief 打开LCD显示
 * @param lcd_ch LCD通道选择 (输入)
 * @return SV_LCD_OK:成功, 其他:失败
 */
sv_lcd_err_t sv_server_lcd_open(sv_uint8_t lcd_ch)
{
    if (s_lcd_var.initialized == SV_FALSE) {
        return SV_LCD_ERROR_NOT_INITIALIZED;
    }

    if (lcd_ch >= SV_LCD_CH_MAX) {
        return SV_LCD_ERROR_PARAM;
    }

    return sv_bsp_lcd_open(lcd_ch);
}

/**
 * @brief 关闭LCD显示
 * @param lcd_ch LCD通道选择 (输入)
 * @return SV_LCD_OK:成功, 其他:失败
 */
sv_lcd_err_t sv_server_lcd_close(sv_uint8_t lcd_ch)
{
    if (s_lcd_var.initialized == SV_FALSE) {
        return SV_LCD_ERROR_NOT_INITIALIZED;
    }

    if (lcd_ch >= SV_LCD_CH_MAX) {
        return SV_LCD_ERROR_PARAM;
    }

    return sv_bsp_lcd_close(lcd_ch);
}

/**
 * @brief 打开UI
 * @param ui_ch UI通道选择 (输入)
 * @return SV_LCD_OK:成功, 其他:失败
 */
sv_lcd_err_t sv_server_lcd_ui_open(sv_lcd_ui_ch_t ui_ch)
{
    if (s_lcd_var.initialized == SV_FALSE) {
        return SV_LCD_ERROR_NOT_INITIALIZED;
    }

    if (ui_ch >= SV_LCD_UI_CH_COUNT) {
        return SV_LCD_ERROR_PARAM;
    }

    return sv_bsp_lcd_ui_open(ui_ch);
}

/**
 * @brief 关闭UI
 * @param ui_ch UI通道选择 (输入)
 * @return SV_LCD_OK:成功, 其他:失败
 */
sv_lcd_err_t sv_server_lcd_ui_close(sv_lcd_ui_ch_t ui_ch)
{
    if (s_lcd_var.initialized == SV_FALSE) {
        return SV_LCD_ERROR_NOT_INITIALIZED;
    }

    if (ui_ch >= SV_LCD_UI_CH_COUNT) {
        return SV_LCD_ERROR_PARAM;
    }

    return sv_bsp_lcd_ui_close(ui_ch);
}

/**
 * @brief 打开视频
 * @param video_ch 视频通道选择 (输入)
 * @return SV_LCD_OK:成功, 其他:失败
 */
sv_lcd_err_t sv_server_lcd_video_open(sv_lcd_video_ch_t video_ch)
{
    if (s_lcd_var.initialized == SV_FALSE) {
        return SV_LCD_ERROR_NOT_INITIALIZED;
    }

    if (video_ch >= SV_LCD_VIDEO_CH_MAX) {
        return SV_LCD_ERROR_PARAM;
    }

    return sv_bsp_lcd_video_open(video_ch);
}

/**
 * @brief 关闭视频
 * @param video_ch 视频通道选择 (输入)
 * @return SV_LCD_OK:成功, 其他:失败
 */
sv_lcd_err_t sv_server_lcd_video_close(sv_lcd_video_ch_t video_ch)
{
    if (s_lcd_var.initialized == SV_FALSE) {
        return SV_LCD_ERROR_NOT_INITIALIZED;
    }

    if (video_ch >= SV_LCD_VIDEO_CH_MAX) {
        return SV_LCD_ERROR_PARAM;
    }

    return sv_bsp_lcd_video_close(video_ch);
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */

/**
 * @brief LVGL handler 线程入口: 创建 UI 并周期性刷新
 */
static void sv_server_lcd_lvgl_thread_entry(void *parameter)
{
    (void)parameter;

    /* LVGL 已由 HAL 层初始化完成, 此处安全创建 HMI UI 树 */
    hmi_user_init();
    SV_LOG_INFO("[SERVER LCD] lvgl thread: hmi_user_init done");
    
    /* LVGL 刷新 + HMI 业务 loop 同节拍:
       每次 lv_task_handler() 后调 hmi_user_loop(delta_ms) (HMI 总入口),
       由它内部转发到 hmi_var_loop() → custom_loop() 状态机,
       使按键/投屏上屏与绘制同步。delta_ms 按 lv_tick 差值计算, 与调用频率无关。 */
    {
        sv_uint32_t last_tick = (sv_uint32_t)lv_tick_get();
        /* 耗时统计: 每次打印 + 每秒平均(ms 精度下 0ms 也能看到平均值) */
        sv_uint32_t prof_start     = (sv_uint32_t)sv_os_get_tick_ms();
        sv_uint32_t prof_cnt       = 0U;
        sv_uint32_t prof_handler_sum = 0U;
        sv_uint32_t prof_hmi_sum     = 0U;

        while (1)
        {
            sv_uint32_t now_tick;
            sv_uint32_t delta_ms;
            sv_uint32_t ms;
            sv_uint32_t t0, t1, t2;
            sv_uint32_t handler_ms, hmi_ms;

            #if 0
            lv_task_handler();
            sv_os_delay_ms(SV_SERVER_LCD_REFRESH_PERIOD_MS);
            #else
            /* 1) lv_task_handler 耗时 */
            t0 = (sv_uint32_t)sv_os_get_tick_ms();
            ms = lv_task_handler();
            t1 = (sv_uint32_t)sv_os_get_tick_ms();
            handler_ms = t1 - t0;

            now_tick = (sv_uint32_t)lv_tick_get();
            delta_ms = now_tick - last_tick;     /* 无符号减法, 回绕也正确 */
            last_tick = now_tick;

            /* 2) hmi_user_loop 耗时 */
            hmi_user_loop(delta_ms);            /* HMI 总入口 → hmi_var_loop → custom_loop */
            t2 = (sv_uint32_t)sv_os_get_tick_ms();
            hmi_ms = t2 - t1;

            /* 每秒汇总打印一次 (每次打印太频繁, 改用 1s 平均) */
            prof_cnt++;
            prof_handler_sum += handler_ms;
            prof_hmi_sum     += hmi_ms;
            if (((sv_uint32_t)sv_os_get_tick_ms() - prof_start) >= 1000U) {
                g_lvgl_thread_fps = prof_cnt;      /* 每秒循环次数 = FPS, 供 UI 显示 */
                if (prof_cnt > 0U) {
                    SV_LOG_INFO("[LCD PROF] 1s over %u frames: handler=%u.%ums(avg) hmi=%u.%ums(avg) lv_next=%ums",
                                (unsigned int)prof_cnt,
                                (unsigned int)(prof_handler_sum * 10U / prof_cnt / 10U),
                                (unsigned int)(prof_handler_sum * 10U / prof_cnt % 10U),
                                (unsigned int)(prof_hmi_sum * 10U / prof_cnt / 10U),
                                (unsigned int)(prof_hmi_sum * 10U / prof_cnt % 10U),
                                (unsigned int)ms);   /* lv_task_handler() 返回值: 距下一 timer 到期 ms */
                }
                prof_start       = (sv_uint32_t)sv_os_get_tick_ms();
                prof_cnt         = 0U;
                prof_handler_sum = 0U;
                prof_hmi_sum     = 0U;
            }

            sv_os_delay_ms(ms);
            #endif
        }
    }
}

/**
 * @brief 创建并启动 LVGL handler 线程
 */
static sv_lcd_err_t sv_server_lcd_start_lvgl_thread(void)
{
    sv_thread_cfg_t thread_cfg = {
        .name       = "lvgl",
        .entry      = sv_server_lcd_lvgl_thread_entry,
        .arg        = SV_OS_NULL,
        .stack_size = SV_SERVER_LCD_LVGL_STACK_SIZE,
        .priority   = SV_SERVER_LCD_LVGL_PRIORITY,
    };

    s_lcd_var.lvgl_thread = sv_thread_create(&thread_cfg);
    if (s_lcd_var.lvgl_thread.handle == SV_OS_NULL) {
        SV_LOG_INFO("[SERVER LCD] start thread: create FAILED");
        return SV_LCD_ERROR_HARDWARE;
    }

    sv_thread_startup(s_lcd_var.lvgl_thread);
    SV_LOG_INFO("[SERVER LCD] start thread: lvgl handler thread started");

    return SV_LCD_OK;
}
