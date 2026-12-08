#ifndef PAGE_NV_PAGE_H
#define PAGE_NV_PAGE_H

#include "lvgl.h"

/* nv_page 页面创建函数 */
void nv_page_create(lv_obj_t * parent);
/* nv_page 页面事件创建函数(加载时由hmi_page_load调用) */
void nv_page_event_create(lv_obj_t * parent);
/* nv_page 页面事件销毁函数(卸载时由hmi_page_unload调用, 事件随容器销毁自动回收) */
void nv_page_event_destroy(lv_obj_t * parent);

#endif /* PAGE_NV_PAGE_H */
