/**
 * @file app_two_point_page.h
 * @brief 双指针界面模块：状态/变量用结构体封装，对外暴露 init/loop/enter/exit
 */
#ifndef APP_TWO_POINT_PAGE_H
#define APP_TWO_POINT_PAGE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    APP_TWO_POINT_STATE_IDLE = 0,
    APP_TWO_POINT_STATE_RUNNING,
    APP_TWO_POINT_STATE_SUSPENDED,
} app_two_point_state_t;

void app_two_point_init(void);
void app_two_point_loop(uint32_t delta_ms);
void app_two_point_enter(void);
void app_two_point_exit(void);
app_two_point_state_t app_two_point_get_state(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_TWO_POINT_PAGE_H */
