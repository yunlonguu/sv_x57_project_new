#ifndef PAGE_LOG_PAGE_H
#define PAGE_LOG_PAGE_H

#include "lvgl.h"

/* log_page 页面创建函数 */
void log_page_create(lv_obj_t * parent);
/* log_page 页面事件创建函数(加载时由hmi_page_load调用) */
void log_page_event_create(lv_obj_t * parent);
/* log_page 页面事件销毁函数(卸载时由hmi_page_unload调用, 事件随容器销毁自动回收) */
void log_page_event_destroy(lv_obj_t * parent);

/** @brief 开机/轮播动画帧数 (39 张 JPG) */
#define LOG_PAGE_ANIM_FRAME_CNT     39U

/**
 * @brief 获取动画第 idx 帧的图片路径 (供 app_animation_page 逻辑层切帧)
 * @param[in] idx 帧序号 [0, LOG_PAGE_ANIM_FRAME_CNT)
 * @return 图片路径; idx 越界返回第 0 帧
 */
const char *log_page_anim_get_frame(uint32_t idx);

#endif /* PAGE_LOG_PAGE_H */
