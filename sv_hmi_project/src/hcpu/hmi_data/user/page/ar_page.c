#include "ar_page.h"
#include "../var/hmi_var.h"
#include "../var/hmi_resource.h"
#include "../var/hmi_widgets.h"
#include "../event/ar_page_events.h"
#include "../page/hmi_page_manager.h"
#include "../var/hmi_language.h"

/* ar_page 页面创建函数: 在parent容器中创建所有控件 */
void ar_page_create(lv_obj_t * parent)
{
    static lv_grad_dsc_t empty_grad = {0};
    empty_grad.dir = LV_GRAD_DIR_NONE;
    empty_grad.stops_count = 0;

    /* ===== 父容器 (parent) ===== */
    lv_obj_set_scrollbar_mode(parent, LV_SCROLLBAR_MODE_OFF);
    /* ---- 背景 ---- */
    lv_obj_set_style_bg_color(parent, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(parent, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(parent, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(parent, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(parent, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(parent, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ---- 标识 ---- */
    lv_obj_clear_flag(parent, LV_OBJ_FLAG_SCROLL_CHAIN_HOR | LV_OBJ_FLAG_SCROLL_CHAIN_VER | LV_OBJ_FLAG_SCROLL_CHAIN | LV_OBJ_FLAG_PRESS_LOCK | LV_OBJ_FLAG_GESTURE_BUBBLE);

    /* ===== 控件: ui_container_1 ===== */
    /* ---- 基础属性 ---- */
    /* 创建对象: container_1 */
    ui_container_1 = lv_obj_create(parent);
    lv_obj_set_size(ui_container_1, 800, 480);
    lv_obj_set_scrollbar_mode(ui_container_1, LV_SCROLLBAR_MODE_OFF);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_container_1, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_container_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_container_1, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_container_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_container_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_container_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_container_1, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_container_1, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_container_1, lv_color_hex(0xE0E0E0), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_container_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_container_1, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_container_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_container_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_container_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_container_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_container_1, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_container_1, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_container_1, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_container_1, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_container_1, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_container_1, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_container_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_container_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_container_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_container_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_container_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_container_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_qrcode_1 ===== */
    /* ---- 基础属性 ---- */
    /* 创建二维码: qrcode_1 */
    ui_qrcode_1 = lv_qrcode_create(ui_container_1);                       /* LVGL 8.3: 仅 parent */
    lv_qrcode_setparam(ui_qrcode_1, 200, lv_color_hex(0x000000), lv_color_hex(0xFFFFFF));
    lv_obj_set_pos(ui_qrcode_1, 278, 118);
    /* ---- 核心属性 ---- */
    const char * ui_qrcode_1_data = "https://www.sv-elec.com";
    lv_qrcode_update(ui_qrcode_1, ui_qrcode_1_data, 23);
    /* ===== 控件: ui_label_1 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: label_1 */
    ui_label_1 = lv_label_create(ui_container_1);
    lv_obj_set_pos(ui_label_1, 263, 49);
    lv_obj_set_size(ui_label_1, 230, 44);
    lv_label_set_text(ui_label_1, "请扫码连接设备");
    lv_label_set_long_mode(ui_label_1, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_label_1, 0);
    lv_label_set_text_sel_end(ui_label_1, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_label_1, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_label_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_label_1, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_label_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_label_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_label_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_label_1, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_label_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_label_1, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_label_1, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_label_1, font_ARIALUNI_32, "ARIALUNI", 32);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_label_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_label_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_label_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_label_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_label_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_label_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_label_1, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_label_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_label_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_label_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_label_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_label_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_label_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_label_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_label_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_label_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_label_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_label_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_label_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_label_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_label_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_label_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_label_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_label_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_label_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_label_1, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_label_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_label_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_label_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ---- 登记控件句柄到页面句柄集合 ---- */
    g_widgets_ar_page.ui_container_1 = ui_container_1;
    g_widgets_ar_page.ui_qrcode_1 = ui_qrcode_1;
    g_widgets_ar_page.ui_label_1 = ui_label_1;
}

/* ar_page 页面事件创建函数: 透传当前页容器 parent 给事件聚合初始化函数 */
void ar_page_event_create(lv_obj_t * parent)
{
    /* 透传当前页容器 parent: 页面级事件需注册在页面容器上 */
    events_init_ar_page(parent);
}

/* ar_page 页面事件销毁函数: 接口对称(事件随容器销毁由LVGL自动回收, 无需手动反注册) */
void ar_page_event_destroy(lv_obj_t * parent)
{
    /* 页面事件通过 lv_obj_add_event_cb 注册在页面容器 parent 上; */
    /* 卸载时 hmi_page_unload 会 lv_obj_del(parent), LVGL 析构自动 lv_event_remove_all 回收事件, 此处无需操作 */
    LV_UNUSED(parent);
    /* 清空本页控件句柄集合, 避免变量联动访问已销毁控件的悬空指针 */
    hmi_widgets_ar_page_clear();
}
