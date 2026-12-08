#ifndef HMI_USER_H
#define HMI_USER_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

/* 资源声明 */
#include "var/hmi_resource.h"
/* 全局变量声明 */
#include "var/hmi_var.h"
/* 页面控件句柄集合 */
#include "var/hmi_widgets.h"
/* 事件回调声明 (按页面拆分) */
#include "event/log_page_events.h"
#include "event/two_point_page_events.h"
#include "event/one_point_page_events.h"
#include "event/ar_page_events.h"
#include "event/oat_page_events.h"
#include "event/nv_page_events.h"
/* 页面管理器 */
#include "page/hmi_page_manager.h"
#include "page/log_page.h"
#include "page/two_point_page.h"
#include "page/one_point_page.h"
#include "page/ar_page.h"
#include "page/oat_page.h"
#include "page/nv_page.h"

/* HMI初始化: 注册页面, 加载并显示首页 */
void hmi_user_init(void);
/* 用户周期调度接口, 由主循环周期调用, delta_ms为距上次调用的毫秒数 */
void hmi_user_loop(uint32_t delta_ms);

#ifdef __cplusplus
}
#endif

#endif /* HMI_USER_H */
