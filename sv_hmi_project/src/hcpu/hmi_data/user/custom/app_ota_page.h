/**
 * @file app_ota_page.h
 * @brief OTA 界面模块：状态/变量用结构体封装
 */
#ifndef APP_OTA_PAGE_H
#define APP_OTA_PAGE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    APP_OTA_STATE_IDLE = 0,
    APP_OTA_STATE_RUNNING,
    APP_OTA_STATE_SUSPENDED,
    APP_OTA_STATE_UPGRADING,
    APP_OTA_STATE_DONE,
    APP_OTA_STATE_FAILED,
} app_ota_state_t;

void app_ota_init(void);
void app_ota_loop(uint32_t delta_ms);
void app_ota_enter(void);
void app_ota_exit(void);
app_ota_state_t app_ota_get_state(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_OTA_PAGE_H */
