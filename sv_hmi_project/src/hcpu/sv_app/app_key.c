/**
 * @file app_key.c
 * @brief 按键应用层实现 — SK_UP / SK_DOWN / SK_OK / SK_RID
 *
 * @note 按需求直接调用 HAL GPIO 读写, 不经 Server/BSP 层:
 *         hal_gpio_init()     配置引脚为下拉输入 (按下为高)
 *         hal_gpio_get_level() 读取引脚电平
 *       按键消抖与短按/长按判定由 sv_mid_key + sv_key_lib 完成。
 *
 * 硬件引脚 (原理图):
 *   SK_UP_CHECK   → PA92 (GPIO 92)
 *   SK_DOWN_CHECK → PA90 (GPIO 90)
 *   SK_OK_CHECK   → PA88 (GPIO 88)
 *   SK_RID_CHECK  → PA86 (GPIO 86)
 */

#include <string.h>

#include "app_key.h"
#include "sv_mid_key.h"
#include "hal_gpio.h"
#include "hal_common_gpio.h"
#include "common_typedefs.h"
#include "common_log.h"

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** @brief 按键扫描周期 (ms), 与 app_task10ms 调用节奏一致 */
#define APP_KEY_SCAN_PERIOD_MS      10U

/** @brief 按键物理 GPIO 总编号 (GPIOA=0~95) */
#define APP_KEY_PIN_SK_UP           92U     /* PA92 */
#define APP_KEY_PIN_SK_DOWN         90U     /* PA90 */
#define APP_KEY_PIN_SK_OK           88U     /* PA88 */
#define APP_KEY_PIN_SK_RID          86U     /* PA86 */

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief 按键编号 → 物理 GPIO 编号 */
static const sv_uint32_t s_key_pin[APP_KEY_ID_MAX] = {
    APP_KEY_PIN_SK_UP,
    APP_KEY_PIN_SK_DOWN,
    APP_KEY_PIN_SK_OK,
    APP_KEY_PIN_SK_RID
};

/** @brief 模块已初始化标志 */
static sv_bool_t s_inited = SV_FALSE;

/** @brief 用户回调 */
static app_key_callback_t s_cb = SV_NULL;

/** @brief 本周期各按键状态 (1: 按下/低电平, 0: 松开/高电平) */
static sv_uint8_t s_cur_pressed[APP_KEY_ID_MAX] = { 0U };

/** @brief 上一周期各按键状态 (0xFF: 尚未采样) */
static sv_uint8_t s_last_pressed[APP_KEY_ID_MAX] = { 0xFFU, 0xFFU, 0xFFU, 0xFFU };

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */

/**
 * @brief sv_mid_key 的 IO 标识 → 按键编号
 * @param[in] io_id 按键 IO 标识 (SV_KEY_*_TYPE_IO)
 * @return 按键编号(>=0); -1 表示未知标识
 */
static sv_int32_t app_key_io_to_id(uint8_t io_id)
{
    switch (io_id) {
    case SV_KEY_UP_TYPE_IO:
        return (sv_int32_t)APP_KEY_ID_SK_UP;
    case SV_KEY_DOWN_TYPE_IO:
        return (sv_int32_t)APP_KEY_ID_SK_DOWN;
    case SV_KEY_OK_TYPE_IO:
        return (sv_int32_t)APP_KEY_ID_SK_OK;
    case SV_KEY_MODE_TYPE_IO:
        return (sv_int32_t)APP_KEY_ID_SK_RID;
    default:
        return -1;
    }
}

/**
 * @brief 按键编号 → 名称 (日志用)
 * @param[in] id 按键编号
 * @return 名称字符串
 */
static const char *app_key_name(app_key_id_t id)
{
    switch (id) {
    case APP_KEY_ID_SK_UP:
        return "SK_UP";
    case APP_KEY_ID_SK_DOWN:
        return "SK_DOWN";
    case APP_KEY_ID_SK_OK:
        return "SK_OK";
    case APP_KEY_ID_SK_RID:
        return "SK_RID";
    default:
        return "UNKNOWN";
    }
}

/**
 * @brief sv_mid_key 的电平读取回调 (使用本周期采样缓存)
 * @param[in] io_id 按键 IO 标识 (SV_KEY_*_TYPE_IO)
 * @return 1: 按下; 0: 松开或未知标识
 */
static uint8_t app_key_io_get(uint8_t io_id)
{
    sv_int32_t id = app_key_io_to_id(io_id);

    if (id < 0) {
        return 0U;
    }

    return s_cur_pressed[id];
}

/**
 * @brief 中间件事件 → 应用层按键与事件类型
 * @param[in]  evt 中间件事件 (e_key_type)
 * @param[out] id  按键编号
 * @param[out] out 应用层事件 (短按/长按/重复)
 * @return SV_TRUE: 已映射; SV_FALSE: 无需处理
 */
static sv_bool_t app_key_map_event(e_key_type evt, app_key_id_t *id, app_key_evt_t *out)
{
    switch (evt) {
    case e_key_short_up:
        *id = APP_KEY_ID_SK_UP;   *out = APP_KEY_EVT_SHORT;  return SV_TRUE;
    case e_key_long_up:
        *id = APP_KEY_ID_SK_UP;   *out = APP_KEY_EVT_LONG;   return SV_TRUE;
    case e_key_long_repeat_up:
        *id = APP_KEY_ID_SK_UP;   *out = APP_KEY_EVT_REPEAT; return SV_TRUE;

    case e_key_short_down:
        *id = APP_KEY_ID_SK_DOWN; *out = APP_KEY_EVT_SHORT;  return SV_TRUE;
    case e_key_long_down:
        *id = APP_KEY_ID_SK_DOWN; *out = APP_KEY_EVT_LONG;   return SV_TRUE;
    case e_key_long_repeat_dowm:
        *id = APP_KEY_ID_SK_DOWN; *out = APP_KEY_EVT_REPEAT; return SV_TRUE;

    case e_key_short_mode:
    case e_key_connect_short_mode:
        *id = APP_KEY_ID_SK_RID;  *out = APP_KEY_EVT_SHORT;  return SV_TRUE;
    case e_key_Long_mode:
        *id = APP_KEY_ID_SK_RID;  *out = APP_KEY_EVT_LONG;   return SV_TRUE;
    case e_key_long_repeat_mode:
        *id = APP_KEY_ID_SK_RID;  *out = APP_KEY_EVT_REPEAT; return SV_TRUE;

    case e_key_short_ok:
    case e_key_connect_short_ok:
        *id = APP_KEY_ID_SK_OK;   *out = APP_KEY_EVT_SHORT;  return SV_TRUE;
    case e_key_long_ok:
        *id = APP_KEY_ID_SK_OK;   *out = APP_KEY_EVT_LONG;   return SV_TRUE;
    case e_key_long_repeat_ok:
        *id = APP_KEY_ID_SK_OK;   *out = APP_KEY_EVT_REPEAT; return SV_TRUE;

    default:
        return SV_FALSE;
    }
}

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

void app_key_init(void)
{
    sv_uint32_t i;

    if (s_inited == SV_TRUE) {
        return;                                 /* 幂等 */
    }

    /* 1. 逐路配置为下拉输入 (按下为高) */
    for (i = 0U; i < (sv_uint32_t)APP_KEY_ID_MAX; i++) {
        sv_hal_gpio_config_t cfg;
        sv_io_in_err_t       ret;

        (void)memset(&cfg, 0, sizeof(cfg));
        cfg.gpio_pin            = s_key_pin[i];
        cfg.gpio_mode           = SV_GPIO_MODE_INPUT;
        cfg.gpio_pull           = SV_GPIO_PULL_DOWN; /* 按下为高, 未按下为低 */
        cfg.gpio_level          = SV_GPIO_LEVEL_LOW;
        cfg.gpio_out_type       = SV_GPIO_OUT_TYPE_PP;
        cfg.gpio_alternate_func = SV_GPIO_FUN_CTL_GPIO;

        ret = hal_gpio_init(&cfg);
        if (ret != SV_IO_IN_OK) {
            SV_LOG_INFO("APP_KEY: pin %u init failed (%d)",
                        (unsigned int)cfg.gpio_pin, (int)ret);
            return;
        }
    }

    /* 2. 注册电平读取回调并初始化中间件状态机 */
    sv_key_set_io_get_callback(app_key_io_get);
    sv_bsp_key_init(APP_KEY_SCAN_PERIOD_MS);

    /* 3. 采样初始电平并打印, 便于确认硬件默认状态 */
    for (i = 0U; i < (sv_uint32_t)APP_KEY_ID_MAX; i++) {
        sv_int8_t  lv      = hal_gpio_get_level(&s_key_pin[i]);
        sv_uint8_t pressed = (lv != 0) ? 1U : 0U;

        s_cur_pressed[i]  = pressed;
        s_last_pressed[i] = pressed;

        SV_LOG_INFO("APP_KEY: %s init %s",
                    app_key_name((app_key_id_t)i),
                    (pressed != 0U) ? "PRESSED" : "RELEASED");
    }

    s_inited = SV_TRUE;
    SV_LOG_INFO("APP_KEY: init ok (PA92/PA90/PA88/PA86, scan %ums)",
                (unsigned int)APP_KEY_SCAN_PERIOD_MS);
}

void app_key_task(void)
{
    e_key_type    evt;
    app_key_id_t  id;
    app_key_evt_t out;
    sv_uint32_t   i;

    if (s_inited == SV_FALSE) {
        return;
    }

    /* 1. 采样四路电平: 仅在"按下"瞬间打印, 松开不打印 */
    for (i = 0U; i < (sv_uint32_t)APP_KEY_ID_MAX; i++) {
        sv_int8_t  lv      = hal_gpio_get_level(&s_key_pin[i]);
        sv_uint8_t pressed = (lv != 0) ? 1U : 0U;

        s_cur_pressed[i] = pressed;

        if (pressed != s_last_pressed[i]) {
            s_last_pressed[i] = pressed;
            if (pressed != 0U) {
                SV_LOG_INFO("APP_KEY: %s PRESSED", app_key_name((app_key_id_t)i));
            }
        }
    }

    /* 2. 推进中间件状态机, 取本周期事件 */
    evt = sv_key_get_key_type();
    if (evt == e_key_type_advile) {
        return;
    }

    if (app_key_map_event(evt, &id, &out) != SV_TRUE) {
        return;
    }

    SV_LOG_INFO("APP_KEY: %s %s",
                (id == APP_KEY_ID_SK_UP)   ? "SK_UP"   :
                (id == APP_KEY_ID_SK_DOWN) ? "SK_DOWN" :
                (id == APP_KEY_ID_SK_OK)   ? "SK_OK"   : "SK_RID",
                (out == APP_KEY_EVT_SHORT)  ? "SHORT" :
                (out == APP_KEY_EVT_LONG)   ? "LONG"  : "REPEAT");

    if (s_cb != SV_NULL) {
        s_cb(id, out);
    }
}

void app_key_set_callback(app_key_callback_t cb)
{
    s_cb = cb;
}

sv_bool_t app_key_is_pressed(app_key_id_t id)
{
    sv_int8_t level;

    if ((sv_uint32_t)id >= (sv_uint32_t)APP_KEY_ID_MAX) {
        return SV_FALSE;
    }

    level = hal_gpio_get_level(&s_key_pin[id]);

    /* 按键电路为高有效: 高电平表示按下 */
    return (level != 0) ? SV_TRUE : SV_FALSE;
}
