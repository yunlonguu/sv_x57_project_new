/**
 * @file app_font.h
 * @brief 字库初始化模块：参考 hmi_page_load_fonts, 加载矢量字库 + 禁用内置字体
 *
 * 分层：custom.c → app_font.c → SDK (lvsf_font / lv_freetype)
 *   由 custom_init() 调用, 在 UI 创建前完成字库加载。
 */
#ifndef APP_FONT_H
#define APP_FONT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    APP_FONT_STATE_IDLE = 0,
    APP_FONT_STATE_READY,
    APP_FONT_STATE_FAILED,
} app_font_state_t;

/** @brief 初始化字库 (幂等): 启动 freetype + 加载 ttf + 设置默认字体 */
void app_font_init(void);

/** @brief 查询字库状态 */
app_font_state_t app_font_get_state(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_FONT_H */
