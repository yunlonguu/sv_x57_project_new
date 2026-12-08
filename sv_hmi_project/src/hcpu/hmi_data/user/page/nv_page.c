#include "nv_page.h"
#include "../var/hmi_var.h"
#include "../var/hmi_resource.h"
#include "../var/hmi_widgets.h"
#include "../event/nv_page_events.h"
#include "../page/hmi_page_manager.h"
#include "../var/hmi_language.h"
#include "../custom/app_ui_optimize_api.h" /* UI 优化公共 API: 静态文本 txtimg */

/* nv_page 页面创建函数: 在parent容器中创建所有控件 */
void nv_page_create(lv_obj_t * parent)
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

    /* ===== 控件: ui_container_2 ===== */
    /* ---- 基础属性 ---- */
    /* 创建对象: container_2 */
    ui_container_2 = lv_obj_create(parent);
    lv_obj_set_pos(ui_container_2, 0, 100);
    lv_obj_set_size(ui_container_2, 800, 380);
    lv_obj_set_scrollbar_mode(ui_container_2, LV_SCROLLBAR_MODE_OFF);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_container_2, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_container_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_container_2, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_container_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_container_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_container_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_container_2, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_container_2, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_container_2, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_container_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_container_2, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_container_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_container_2, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_container_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_container_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_container_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_container_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_container_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_container_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_container_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_container_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_container_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_container_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_container_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_container_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_container_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_container_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_nv_img (投屏画面显示目标, 挂在 container_2 下) ===== */
    ui_nv_img = lv_img_create(ui_container_2);
    lv_obj_set_pos(ui_nv_img, 0, 0);            /* 相对 container_2 (0,0) = 屏幕绝对 (0,100) */
    lv_obj_set_size(ui_nv_img, 800, 300);       /* 与投屏 JPG 分辨率一致, 上屏时按实际 jpg_w/h 再 set_size */
    lv_obj_set_style_bg_opa(ui_nv_img, LV_OPA_TRANSP, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_add_flag(ui_nv_img, LV_OBJ_FLAG_HIDDEN);   /* 无投屏帧时隐藏 */

    /* ===== 控件: ui_container_3 ===== */
    /* ---- 基础属性 ---- */
    /* 创建对象: container_3 */
    ui_container_3 = lv_obj_create(parent);
    lv_obj_set_size(ui_container_3, 800, 100);
    lv_obj_set_scrollbar_mode(ui_container_3, LV_SCROLLBAR_MODE_OFF);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_container_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_container_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_container_3, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_container_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_container_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_container_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_container_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_container_3, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_container_3, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_container_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_container_3, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_container_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_container_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_container_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_container_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_container_3, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_container_3, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_container_3, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_container_3, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_container_3, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_container_3, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_container_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_container_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_container_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_container_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_container_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_container_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_image_26 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: image_26 */
    ui_image_26 = lv_img_create(ui_container_3);
    lv_obj_set_pos(ui_image_26, -4, -12);
    lv_obj_set_size(ui_image_26, 28, 18);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_image_26, "/RES/img_signal_4.ezip");
    lv_img_set_zoom(ui_image_26, 256);
    lv_img_set_pivot(ui_image_26, 14, 9);
    lv_img_set_angle(ui_image_26, 0);
    lv_img_set_offset_x(ui_image_26, 0);
    lv_img_set_offset_y(ui_image_26, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_image_26, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_image_26, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_image_26, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_image_26, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_image_26, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_image_26, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_image_26, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_image_26, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_image_26, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_image_26, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_image_26, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_image_26, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_image_26, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_image_26, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_image_26, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_image_26, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_image_26, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_image_26, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_image_26, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_image_26, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_image_26, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_image_26, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_image_26, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_image_26, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_image_26, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_image_26, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_image_26, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_image_26, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_image_26, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_image_27 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: image_27 */
    ui_image_27 = lv_img_create(ui_container_3);
    lv_obj_set_pos(ui_image_27, -6, 37);
    lv_obj_set_size(ui_image_27, 30, 30);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_image_27, "/RES/img_menu_music_icon.ezip");
    lv_img_set_zoom(ui_image_27, 256);
    lv_img_set_pivot(ui_image_27, 15, 15);
    lv_img_set_angle(ui_image_27, 0);
    lv_img_set_offset_x(ui_image_27, 0);
    lv_img_set_offset_y(ui_image_27, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_image_27, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_image_27, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_image_27, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_image_27, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_image_27, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_image_27, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_image_27, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_image_27, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_image_27, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_image_27, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_image_27, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_image_27, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_image_27, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_image_27, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_image_27, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_image_27, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_image_27, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_image_27, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_image_27, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_image_27, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_image_27, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_image_27, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_image_27, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_image_27, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_image_27, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_image_27, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_image_27, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_image_27, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_image_27, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_label_11 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: label_11 */
    ui_label_11 = lv_label_create(ui_container_3);
    lv_obj_set_pos(ui_label_11, 32, 37);
    lv_obj_set_size(ui_label_11, 229, 24);
    lv_label_set_text(ui_label_11, "都怪我 没治愈我的伤");
    lv_label_set_long_mode(ui_label_11, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_label_11, 0);
    lv_label_set_text_sel_end(ui_label_11, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_label_11, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_label_11, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_label_11, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_label_11, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_label_11, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_label_11, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_label_11, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_label_11, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_label_11, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_label_11, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_label_11, font_HuaWenHuPo_24, "HuaWenHuPo", 24);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_label_11, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_label_11, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_label_11, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_label_11, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_label_11, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_label_11, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_label_11, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_label_11, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_label_11, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_label_11, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_label_11, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_label_11, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_label_11, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_label_11, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_label_11, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_label_11, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_label_11, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_label_11, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_label_11, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_label_11, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_label_11, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_label_11, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_label_11, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_label_11, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_label_11, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_label_11, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_label_11, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_label_11, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_label_11, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_image_29 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: image_29 */
    ui_image_29 = lv_img_create(ui_container_3);
    lv_obj_set_pos(ui_image_29, 32, -15);
    lv_obj_set_size(ui_image_29, 16, 24);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_image_29, "/RES/img_ui_197.ezip");
    lv_img_set_zoom(ui_image_29, 256);
    lv_img_set_pivot(ui_image_29, 8, 12);
    lv_img_set_angle(ui_image_29, 0);
    lv_img_set_offset_x(ui_image_29, 0);
    lv_img_set_offset_y(ui_image_29, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_image_29, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_image_29, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_image_29, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_image_29, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_image_29, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_image_29, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_image_29, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_image_29, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_image_29, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_image_29, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_image_29, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_image_29, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_image_29, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_image_29, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_image_29, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_image_29, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_image_29, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_image_29, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_image_29, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_image_29, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_image_29, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_image_29, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_image_29, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_image_29, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_image_29, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_image_29, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_image_29, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_image_29, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_image_29, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_image_30 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: image_30 */
    ui_image_30 = lv_img_create(ui_container_3);
    lv_obj_set_pos(ui_image_30, 61, -15);
    lv_obj_set_size(ui_image_30, 28, 25);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_image_30, "/RES/img_ui_198.ezip");
    lv_img_set_zoom(ui_image_30, 256);
    lv_img_set_pivot(ui_image_30, 14, 12);
    lv_img_set_angle(ui_image_30, 0);
    lv_img_set_offset_x(ui_image_30, 0);
    lv_img_set_offset_y(ui_image_30, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_image_30, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_image_30, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_image_30, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_image_30, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_image_30, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_image_30, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_image_30, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_image_30, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_image_30, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_image_30, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_image_30, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_image_30, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_image_30, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_image_30, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_image_30, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_image_30, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_image_30, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_image_30, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_image_30, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_image_30, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_image_30, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_image_30, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_image_30, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_image_30, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_image_30, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_image_30, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_image_30, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_image_30, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_image_30, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_image_31 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: image_31 */
    ui_image_31 = lv_img_create(ui_container_3);
    lv_obj_set_pos(ui_image_31, 96, -16);
    lv_obj_set_size(ui_image_31, 27, 25);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_image_31, "/RES/img_ui_199.ezip");
    lv_img_set_zoom(ui_image_31, 256);
    lv_img_set_pivot(ui_image_31, 13, 12);
    lv_img_set_angle(ui_image_31, 0);
    lv_img_set_offset_x(ui_image_31, 0);
    lv_img_set_offset_y(ui_image_31, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_image_31, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_image_31, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_image_31, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_image_31, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_image_31, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_image_31, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_image_31, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_image_31, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_image_31, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_image_31, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_image_31, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_image_31, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_image_31, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_image_31, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_image_31, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_image_31, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_image_31, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_image_31, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_image_31, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_image_31, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_image_31, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_image_31, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_image_31, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_image_31, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_image_31, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_image_31, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_image_31, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_image_31, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_image_31, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_label_12 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: label_12 */
    ui_label_12 = lv_label_create(ui_container_3);
    lv_obj_set_pos(ui_label_12, 348, -21);
    lv_obj_set_size(ui_label_12, 160, 99);
    lv_label_set_text(ui_label_12, "199");
    lv_label_set_long_mode(ui_label_12, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_label_12, 0);
    lv_label_set_text_sel_end(ui_label_12, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_label_12, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_label_12, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_label_12, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_label_12, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_label_12, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_label_12, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_label_12, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_label_12, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_label_12, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_label_12, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_label_12, font_montserratMedium_96, "montserratMedium", 96);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_label_12, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_label_12, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_label_12, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_label_12, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_label_12, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_label_12, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_label_12, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_label_12, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_label_12, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_label_12, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_label_12, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_label_12, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_label_12, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_label_12, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_label_12, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_label_12, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_label_12, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_label_12, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_label_12, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_label_12, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_label_12, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_label_12, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_label_12, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_label_12, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_label_12, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_label_12, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_label_12, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_label_12, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_label_12, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_label_13 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: label_13 */
    ui_label_13 = app_ui_optimize_txtimg_create(ui_container_3);
    lv_obj_set_pos(ui_label_13, 502, 44);
    lv_obj_set_size(ui_label_13, 65, 33);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_label_13, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_label_13, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_label_13, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_label_13, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_label_13, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_label_13, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_label_13, lv_color_hex(0xF5F5F5), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_label_13, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_label_13, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_label_13, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_label_13, font_montserratMedium_24, "montserratMedium", 24);
    app_ui_optimize_txtimg_set_text(ui_label_13, "km/h");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_label_13, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_label_13, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_label_13, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_label_13, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_label_13, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_label_13, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_label_13, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_label_13, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_label_13, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_label_13, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_label_13, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_label_13, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_label_13, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_label_13, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_label_13, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_label_13, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_label_13, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_label_13, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_label_13, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_label_13, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_label_13, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_label_13, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_label_13, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_label_13, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_label_13, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_label_13, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_label_13, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_label_13, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_label_13, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_image_33 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: image_33 */
    ui_image_33 = lv_img_create(ui_container_3);
    lv_obj_set_pos(ui_image_33, 620, -11);
    lv_obj_set_size(ui_image_33, 35, 27);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_image_33, "/RES/img_tpms_u002dicon.ezip");
    lv_img_set_zoom(ui_image_33, 256);
    lv_img_set_pivot(ui_image_33, 17, 13);
    lv_img_set_angle(ui_image_33, 0);
    lv_img_set_offset_x(ui_image_33, 0);
    lv_img_set_offset_y(ui_image_33, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_image_33, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_image_33, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_image_33, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_image_33, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_image_33, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_image_33, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_image_33, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_image_33, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_image_33, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_image_33, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_image_33, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_image_33, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_image_33, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_image_33, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_image_33, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_image_33, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_image_33, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_image_33, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_image_33, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_image_33, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_image_33, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_image_33, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_image_33, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_image_33, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_image_33, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_image_33, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_image_33, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_image_33, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_image_33, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_image_34 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: image_34 */
    ui_image_34 = lv_img_create(ui_container_3);
    lv_obj_set_pos(ui_image_34, 732, -11);
    lv_obj_set_size(ui_image_34, 35, 27);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_image_34, "/RES/img_mt.ezip");
    lv_img_set_zoom(ui_image_34, 256);
    lv_img_set_pivot(ui_image_34, 17, 13);
    lv_img_set_angle(ui_image_34, 0);
    lv_img_set_offset_x(ui_image_34, 0);
    lv_img_set_offset_y(ui_image_34, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_image_34, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_image_34, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_image_34, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_image_34, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_image_34, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_image_34, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_image_34, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_image_34, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_image_34, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_image_34, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_image_34, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_image_34, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_image_34, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_image_34, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_image_34, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_image_34, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_image_34, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_image_34, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_image_34, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_image_34, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_image_34, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_image_34, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_image_34, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_image_34, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_image_34, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_image_34, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_image_34, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_image_34, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_image_34, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_image_35 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: image_35 */
    ui_image_35 = lv_img_create(ui_container_3);
    lv_obj_set_pos(ui_image_35, 674, -11);
    lv_obj_set_size(ui_image_35, 39, 27);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_image_35, "/RES/img_ef.ezip");
    lv_img_set_zoom(ui_image_35, 256);
    lv_img_set_pivot(ui_image_35, 19, 13);
    lv_img_set_angle(ui_image_35, 0);
    lv_img_set_offset_x(ui_image_35, 0);
    lv_img_set_offset_y(ui_image_35, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_image_35, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_image_35, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_image_35, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_image_35, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_image_35, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_image_35, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_image_35, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_image_35, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_image_35, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_image_35, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_image_35, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_image_35, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_image_35, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_image_35, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_image_35, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_image_35, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_image_35, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_image_35, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_image_35, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_image_35, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_image_35, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_image_35, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_image_35, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_image_35, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_image_35, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_image_35, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_image_35, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_image_35, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_image_35, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_nv_cpu_ctr ===== */
    /* ---- 基础属性 ---- */
    /* 创建对象: nv_cpu_ctr */
    ui_nv_cpu_ctr = lv_obj_create(ui_container_3);
    lv_obj_set_pos(ui_nv_cpu_ctr, 638, 16);
    lv_obj_set_size(ui_nv_cpu_ctr, 135, 61);
    lv_obj_set_scrollbar_mode(ui_nv_cpu_ctr, LV_SCROLLBAR_MODE_OFF);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_nv_cpu_ctr, lv_color_hex(0xFF0000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_nv_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_nv_cpu_ctr, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_nv_cpu_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_nv_cpu_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_nv_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_nv_cpu_ctr, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_nv_cpu_ctr, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_nv_cpu_ctr, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_nv_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_nv_cpu_ctr, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_nv_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_nv_cpu_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_nv_cpu_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_nv_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_nv_cpu_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_nv_cpu_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_nv_cpu_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_nv_cpu_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_nv_cpu_ctr, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_nv_cpu_ctr, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_nv_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_nv_cpu_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_nv_cpu_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_nv_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_nv_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_nv_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_nv_point_fps ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: nv_point__fps */
    ui_nv_point_fps = app_ui_optimize_txtimg_create(ui_nv_cpu_ctr);
    lv_obj_set_pos(ui_nv_point_fps, -12, -17);
    lv_obj_set_size(ui_nv_point_fps, 52, 31);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_nv_point_fps, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_nv_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_nv_point_fps, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_nv_point_fps, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_nv_point_fps, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_nv_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_nv_point_fps, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_nv_point_fps, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_nv_point_fps, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_nv_point_fps, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_nv_point_fps, font_arial_24, "arial", 24);
    app_ui_optimize_txtimg_set_text(ui_nv_point_fps, "fps:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_nv_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_nv_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_nv_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_nv_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_nv_point_fps, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_nv_point_fps, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_nv_point_fps, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_nv_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_nv_point_fps, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_nv_point_fps, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_nv_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_nv_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_nv_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_nv_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_nv_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_nv_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_nv_point_fps, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_nv_point_fps, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_nv_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_nv_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_nv_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_nv_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_nv_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_nv_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_nv_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_nv_point_fps, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_nv_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_nv_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_nv_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_nv_cpu ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: nv_cpu */
    ui_nv_cpu = app_ui_optimize_txtimg_create(ui_nv_cpu_ctr);
    lv_obj_set_pos(ui_nv_cpu, -15, 9);
    lv_obj_set_size(ui_nv_cpu, 52, 31);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_nv_cpu, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_nv_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_nv_cpu, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_nv_cpu, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_nv_cpu, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_nv_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_nv_cpu, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_nv_cpu, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_nv_cpu, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_nv_cpu, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_nv_cpu, font_arial_24, "arial", 24);
    app_ui_optimize_txtimg_set_text(ui_nv_cpu, "cpu:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_nv_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_nv_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_nv_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_nv_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_nv_cpu, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_nv_cpu, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_nv_cpu, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_nv_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_nv_cpu, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_nv_cpu, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_nv_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_nv_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_nv_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_nv_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_nv_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_nv_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_nv_cpu, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_nv_cpu, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_nv_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_nv_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_nv_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_nv_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_nv_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_nv_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_nv_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_nv_cpu, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_nv_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_nv_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_nv_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_nv_fps_text ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: nv_fps_text */
    ui_nv_fps_text = lv_label_create(ui_nv_cpu_ctr);
    lv_obj_set_pos(ui_nv_fps_text, 40, -17);
    lv_obj_set_size(ui_nv_fps_text, 63, 31);
    lv_label_set_text(ui_nv_fps_text, "100%");
    lv_label_set_long_mode(ui_nv_fps_text, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_nv_fps_text, 0);
    lv_label_set_text_sel_end(ui_nv_fps_text, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_nv_fps_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_nv_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_nv_fps_text, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_nv_fps_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_nv_fps_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_nv_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_nv_fps_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_nv_fps_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_nv_fps_text, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_nv_fps_text, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_nv_fps_text, font_arial_24, "arial", 24);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_nv_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_nv_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_nv_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_nv_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_nv_fps_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_nv_fps_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_nv_fps_text, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_nv_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_nv_fps_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_nv_fps_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_nv_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_nv_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_nv_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_nv_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_nv_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_nv_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_nv_fps_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_nv_fps_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_nv_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_nv_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_nv_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_nv_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_nv_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_nv_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_nv_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_nv_fps_text, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_nv_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_nv_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_nv_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_nv_cpu_text ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: nv_cpu_text */
    ui_nv_cpu_text = lv_label_create(ui_nv_cpu_ctr);
    lv_obj_set_pos(ui_nv_cpu_text, 40, 14);
    lv_obj_set_size(ui_nv_cpu_text, 63, 31);
    lv_label_set_text(ui_nv_cpu_text, "100%");
    lv_label_set_long_mode(ui_nv_cpu_text, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_nv_cpu_text, 0);
    lv_label_set_text_sel_end(ui_nv_cpu_text, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_nv_cpu_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_nv_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_nv_cpu_text, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_nv_cpu_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_nv_cpu_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_nv_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_nv_cpu_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_nv_cpu_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_nv_cpu_text, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_nv_cpu_text, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_nv_cpu_text, font_arial_24, "arial", 24);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_nv_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_nv_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_nv_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_nv_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_nv_cpu_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_nv_cpu_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_nv_cpu_text, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_nv_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_nv_cpu_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_nv_cpu_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_nv_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_nv_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_nv_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_nv_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_nv_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_nv_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_nv_cpu_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_nv_cpu_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_nv_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_nv_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_nv_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_nv_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_nv_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_nv_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_nv_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_nv_cpu_text, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_nv_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_nv_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_nv_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ---- 登记控件句柄到页面句柄集合 ---- */
    g_widgets_nv_page.ui_container_2 = ui_container_2;
    g_widgets_nv_page.ui_nv_img = ui_nv_img;
    g_widgets_nv_page.ui_container_3 = ui_container_3;
    g_widgets_nv_page.ui_image_26 = ui_image_26;
    g_widgets_nv_page.ui_image_27 = ui_image_27;
    g_widgets_nv_page.ui_label_11 = ui_label_11;
    g_widgets_nv_page.ui_image_29 = ui_image_29;
    g_widgets_nv_page.ui_image_30 = ui_image_30;
    g_widgets_nv_page.ui_image_31 = ui_image_31;
    g_widgets_nv_page.ui_label_12 = ui_label_12;
    g_widgets_nv_page.ui_label_13 = ui_label_13;
    g_widgets_nv_page.ui_image_33 = ui_image_33;
    g_widgets_nv_page.ui_image_34 = ui_image_34;
    g_widgets_nv_page.ui_image_35 = ui_image_35;
    g_widgets_nv_page.ui_nv_cpu_ctr = ui_nv_cpu_ctr;
    g_widgets_nv_page.ui_nv_point_fps = ui_nv_point_fps;
    g_widgets_nv_page.ui_nv_cpu = ui_nv_cpu;
    g_widgets_nv_page.ui_nv_fps_text = ui_nv_fps_text;
    g_widgets_nv_page.ui_nv_cpu_text = ui_nv_cpu_text;
}

/* nv_page 页面事件创建函数: 透传当前页容器 parent 给事件聚合初始化函数 */
void nv_page_event_create(lv_obj_t * parent)
{
    /* 透传当前页容器 parent: 页面级事件需注册在页面容器上 */
    events_init_nv_page(parent);
}

/* nv_page 页面事件销毁函数: 接口对称(事件随容器销毁由LVGL自动回收, 无需手动反注册) */
void nv_page_event_destroy(lv_obj_t * parent)
{
    /* 页面事件通过 lv_obj_add_event_cb 注册在页面容器 parent 上; */
    /* 卸载时 hmi_page_unload 会 lv_obj_del(parent), LVGL 析构自动 lv_event_remove_all 回收事件, 此处无需操作 */
    LV_UNUSED(parent);
    /* 清空本页控件句柄集合, 避免变量联动访问已销毁控件的悬空指针 */
    hmi_widgets_nv_page_clear();
}
