/**
 * @file app_qrcode_page.h
 * @brief 二维码界面模块：状态/变量用结构体封装
 */
#ifndef APP_QRCODE_PAGE_H
#define APP_QRCODE_PAGE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    APP_QRCODE_STATE_IDLE = 0,
    APP_QRCODE_STATE_RUNNING,
    APP_QRCODE_STATE_SUSPENDED,
} app_qrcode_state_t;

void app_qrcode_init(void);
void app_qrcode_loop(uint32_t delta_ms);
void app_qrcode_enter(void);
void app_qrcode_exit(void);
app_qrcode_state_t app_qrcode_get_state(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_QRCODE_PAGE_H */
