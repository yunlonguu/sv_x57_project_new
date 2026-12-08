/**
 * @file app_qrcode_page.c
 * @brief 二维码界面实现（框架）
 */
#include "app_qrcode_page.h"
#include "../page/hmi_page_manager.h"   /* hmi_page_find_by_name / navigate_to_anim */
#include "common_log.h"

typedef struct {
    app_qrcode_state_t state;
    uint32_t           tick_ms;
    uint8_t            inited;
    const char        *url;             /* 二维码内容 */
} app_qrcode_ctx_t;

static app_qrcode_ctx_t s_qrcode = {
    .state = APP_QRCODE_STATE_IDLE,
    .url   = "https://www.sv-elec.com",
};

void app_qrcode_init(void)
{
    if (s_qrcode.inited != 0U) return;
    s_qrcode.inited = 1U;
    /* TODO: 创建二维码 UI (page/ar_page.c) */
}

void app_qrcode_loop(uint32_t delta_ms)
{
    s_qrcode.tick_ms += delta_ms;
    /* TODO: 二维码界面周期任务 */
}

void app_qrcode_enter(void)
{
    s_qrcode.state   = APP_QRCODE_STATE_RUNNING;
    s_qrcode.tick_ms = 0U;

    /* 切到二维码界面 (长按上键循环切换需要) */
    int page_idx = hmi_page_find_by_name("ar_page");
    if (page_idx >= 0) {
        hmi_page_navigate_to_anim(page_idx, LV_SCR_LOAD_ANIM_NONE, 0, 0, false, true);
        SV_LOG_INFO("[QRCODE] enter: page_idx=%d", page_idx);
    } else {
        SV_LOG_INFO("[QRCODE] enter: page not found!");
    }
    /* TODO: 用 s_qrcode.url 更新二维码内容 */
}

void app_qrcode_exit(void)
{
    s_qrcode.state = APP_QRCODE_STATE_SUSPENDED;
    /* TODO: 隐藏二维码界面 */
}

app_qrcode_state_t app_qrcode_get_state(void)
{
    return s_qrcode.state;
}
