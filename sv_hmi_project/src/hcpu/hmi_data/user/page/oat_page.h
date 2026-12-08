#ifndef PAGE_OAT_PAGE_H
#define PAGE_OAT_PAGE_H

#include "lvgl.h"

/* oat_page 页面创建函数 */
void oat_page_create(lv_obj_t * parent);
/* oat_page 页面事件创建函数(加载时由hmi_page_load调用) */
void oat_page_event_create(lv_obj_t * parent);
/* oat_page 页面事件销毁函数(卸载时由hmi_page_unload调用, 事件随容器销毁自动回收) */
void oat_page_event_destroy(lv_obj_t * parent);

#endif /* PAGE_OAT_PAGE_H */
