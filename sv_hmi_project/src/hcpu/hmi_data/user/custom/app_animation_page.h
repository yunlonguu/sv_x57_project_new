/**
 * @file app_animation_page.h
 * @brief 开机动画页面：对外接口声明（框架）
 *
 * 分层：custom.c → app_animation_page.c
 *   本模块自持状态机（INIT/BOOT/STEP1/STEP2/STEP3），完成后进入 MAIN。
 *   所有 LVGL 操作只在 loop 内（LVGL 线程）执行。
 */
#ifndef APP_ANIMATION_PAGE_H
#define APP_ANIMATION_PAGE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 动画阶段（MAIN 及之后由主界面模块接管） */
typedef enum {
    APP_ANIM_STATE_INIT       = 0,
    APP_ANIM_STATE_BOOT       = 1,
    APP_ANIM_STATE_STEP1_IMG1 = 2,
    APP_ANIM_STATE_STEP2_CONT = 3,
    APP_ANIM_STATE_STEP3_IMGS = 4,
    APP_ANIM_STATE_MAIN       = 5,
} app_anim_state_t;

/** @brief 初始化动画资源（帧数组、序列对象），进入 INIT 状态 */
void app_animation_init(void);

/**
 * @brief 动画节拍驱动（LVGL 线程调用）
 * @param[in] delta_ms 距上一拍的时间间隔 (ms)
 * @return 当前阶段；返回 APP_ANIM_STATE_MAIN 表示动画结束
 */
app_anim_state_t app_animation_loop(uint32_t delta_ms);

/** @brief 查询当前状态 */
app_anim_state_t app_animation_get_state(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_ANIMATION_PAGE_H */
