#ifndef EVENT_LOG_PAGE_H
#define EVENT_LOG_PAGE_H

#include "lvgl.h"

/* 事件聚合初始化函数: 接收当前页容器parent, 用于注册页面级事件 */
void events_init_log_page(lv_obj_t * parent);

#endif /* EVENT_LOG_PAGE_H */
