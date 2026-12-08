/**
 * @file app_main_page.h
 * @brief 数据访问器 + 主界面状态接口（兼容层）
 *
 * 6 态状态机下, "主界面"已拆成单指针/双指针/导航/二维码/OTA 等独立 page 模块。
 * 本头文件保留:
 *   ① hmi_var_* 数据访问器声明 (供 sv_app/app_bt.c、app_wifi_nv.c 使用)
 *   ② app_main_state_t 通用 page 状态枚举 (历史兼容, 新模块用各自的 state_t)
 */
#ifndef APP_MAIN_PAGE_H
#define APP_MAIN_PAGE_H

#include "common_typedefs.h"

#ifdef __cplusplus
extern "C" {
#endif

/* CMD 70 周期上报取数 / 控制 */
sv_uint32_t hmi_var_get_speed_kmh(void);
sv_uint32_t hmi_var_get_odo_km(void);
sv_uint32_t hmi_var_get_trip_a_kmx10(void);
sv_uint8_t  hmi_var_get_gear(void);
void hmi_var_set_turn_light(sv_uint8_t left_on, sv_uint8_t right_on, sv_uint8_t hazard_on);

/* 控制层 ↔ 数据层访问器 */
sv_uint8_t hmi_var_get_turn_flags(void);
void hmi_var_set_drive_data(sv_int32_t speed, sv_uint32_t trip, sv_uint32_t total, sv_uint8_t gear);
sv_uint8_t hmi_var_get_media_status(void);
sv_uint8_t hmi_var_get_container(void);
void hmi_var_set_container(sv_uint8_t container);

/** @brief 通用 page 状态 (历史兼容) */
typedef enum {
    APP_MAIN_STATE_IDLE      = 0,
    APP_MAIN_STATE_RUNNING   = 1,
    APP_MAIN_STATE_SUSPENDED = 2,
} app_main_state_t;

#ifdef __cplusplus
}
#endif

#endif /* APP_MAIN_PAGE_H */
