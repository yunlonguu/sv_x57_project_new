#include "two_point_page_events.h"
#include "../page/hmi_page_manager.h"
#include "../var/hmi_resource.h"
#include "../var/hmi_var.h"
#include "../var/hmi_widgets.h"
#include "../var/hmi_language.h"
#include "../custom/app_menu_page.h"

/* two_point_page 页面事件聚合初始化函数:
   控件点击回调只发事件(app_menu_ui_req), 跳转逻辑在 app_menu_page.c 模块,
   便于后续触摸→按键迁移(只需换事件来源)。 */
void events_init_two_point_page(lv_obj_t * parent)
{
    LV_UNUSED(parent);
    app_menu_ui_bind_clicks();           /* 绑定 6 个控件的点击事件 */
}
