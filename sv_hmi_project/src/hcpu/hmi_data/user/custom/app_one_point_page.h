/**
 * @file app_one_point_page.h
 * @brief 单指针界面模块：状态/变量用结构体封装，对外暴露 init/loop/enter/exit
 *
 * 分层：custom.c → app_one_point_page.c → page/one_point_page.c (UI 控件)
 */
#ifndef APP_ONE_POINT_PAGE_H
#define APP_ONE_POINT_PAGE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    APP_ONE_POINT_STATE_IDLE = 0,
    APP_ONE_POINT_STATE_RUNNING,
    APP_ONE_POINT_STATE_SUSPENDED,
} app_one_point_state_t;

void app_one_point_init(void);
void app_one_point_loop(uint32_t delta_ms);
void app_one_point_enter(void);
void app_one_point_exit(void);
app_one_point_state_t app_one_point_get_state(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_ONE_POINT_PAGE_H */
