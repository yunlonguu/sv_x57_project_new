/**
 * @file app_ota_page.c
 * @brief OTA 界面实现（框架）
 */
#include "app_ota_page.h"
#include "../page/hmi_page_manager.h"   /* hmi_page_find_by_name / navigate_to_anim */
#include "common_log.h"

typedef struct {
    app_ota_state_t state;
    uint32_t        tick_ms;
    uint8_t         progress;          /* 0~100 */
    uint8_t         inited;
} app_ota_ctx_t;

static app_ota_ctx_t s_ota = {
    .state = APP_OTA_STATE_IDLE,
};

void app_ota_init(void)
{
    if (s_ota.inited != 0U) return;
    s_ota.inited = 1U;
    /* TODO: 创建 OTA UI (page/oat_page.c) */
}

void app_ota_loop(uint32_t delta_ms)
{
    s_ota.tick_ms += delta_ms;
    /* TODO: OTA 进度刷新 / 升级状态机 */
}

void app_ota_enter(void)
{
    s_ota.state   = APP_OTA_STATE_RUNNING;
    s_ota.tick_ms = 0U;
    s_ota.progress = 0U;

    /* 切到升级界面 (长按上键循环切换需要) */
    int page_idx = hmi_page_find_by_name("oat_page");
    if (page_idx >= 0) {
        hmi_page_navigate_to_anim(page_idx, LV_SCR_LOAD_ANIM_NONE, 0, 0, false, true);
        SV_LOG_INFO("[OTA] enter: page_idx=%d", page_idx);
    } else {
        SV_LOG_INFO("[OTA] enter: page not found!");
    }
}

void app_ota_exit(void)
{
    s_ota.state = APP_OTA_STATE_SUSPENDED;
    /* TODO: 隐藏 OTA 界面 */
}

app_ota_state_t app_ota_get_state(void)
{
    return s_ota.state;
}
