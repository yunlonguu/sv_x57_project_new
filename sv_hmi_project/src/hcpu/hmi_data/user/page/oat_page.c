#include "oat_page.h"
#include "../var/hmi_var.h"
#include "../var/hmi_resource.h"
#include "../var/hmi_widgets.h"
#include "../event/oat_page_events.h"
#include "../page/hmi_page_manager.h"
#include "../var/hmi_language.h"

/* oat_page 页面创建函数: 在parent容器中创建所有控件 */
void oat_page_create(lv_obj_t * parent)
{
    static lv_grad_dsc_t empty_grad = {0};
    empty_grad.dir = LV_GRAD_DIR_NONE;
    empty_grad.stops_count = 0;

    /* ===== 父容器 (parent) ===== */
    lv_obj_set_scrollbar_mode(parent, LV_SCROLLBAR_MODE_OFF);
    /* ---- 背景 ---- */
    lv_obj_set_style_bg_color(parent, lv_color_hex(0xF5F5F5), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(parent, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(parent, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(parent, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(parent, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(parent, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ---- 标识 ---- */
    lv_obj_clear_flag(parent, LV_OBJ_FLAG_SCROLL_CHAIN_HOR | LV_OBJ_FLAG_SCROLL_CHAIN_VER | LV_OBJ_FLAG_SCROLL_CHAIN | LV_OBJ_FLAG_PRESS_LOCK | LV_OBJ_FLAG_GESTURE_BUBBLE);
}

/* oat_page 页面事件创建函数: 透传当前页容器 parent 给事件聚合初始化函数 */
void oat_page_event_create(lv_obj_t * parent)
{
    /* 透传当前页容器 parent: 页面级事件需注册在页面容器上 */
    events_init_oat_page(parent);
}

/* oat_page 页面事件销毁函数: 接口对称(事件随容器销毁由LVGL自动回收, 无需手动反注册) */
void oat_page_event_destroy(lv_obj_t * parent)
{
    /* 页面事件通过 lv_obj_add_event_cb 注册在页面容器 parent 上; */
    /* 卸载时 hmi_page_unload 会 lv_obj_del(parent), LVGL 析构自动 lv_event_remove_all 回收事件, 此处无需操作 */
    LV_UNUSED(parent);
    /* 清空本页控件句柄集合, 避免变量联动访问已销毁控件的悬空指针 */
    hmi_widgets_oat_page_clear();
}
