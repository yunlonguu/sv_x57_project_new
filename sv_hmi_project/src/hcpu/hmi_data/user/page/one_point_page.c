#include "one_point_page.h"
#include "../var/hmi_var.h"
#include "../var/hmi_resource.h"
#include "../var/hmi_widgets.h"
#include "../event/one_point_page_events.h"
#include "../page/hmi_page_manager.h"
#include "../var/hmi_language.h"
#include "../custom/app_ui_optimize_api.h" /* UI 优化公共 API: 图片 PSRAM 预加载 */
#include "common_log.h"

/* ============================================================
 * 预解码图片资源 (app_ui_optimize_img_preload → PSRAM, 绘制走 LV_IMG_SRC_VARIABLE)
 * 指针 / 圆弧纹理每 16ms 随指针扫角重绘, 用 dsc 避免每帧路径解码。
 */
static lv_img_dsc_t *s_ptr_dsc = NULL;   /* img_img_pointer_55.bin  指针 */
static lv_img_dsc_t *s_arc_dsc = NULL;   /* img_img_halo_496x496.ezip 圆弧纹理 */
static lv_img_dsc_t *s_bg_dsc  = NULL;   /* img_bg_RGB32.ezip 背景大图 */

/**
 * @brief 预解码一张图到 PSRAM 并设为 lv_img 图源 (移植自老工程 page1.c)
 * @param[in]  img  目标 lv_img 控件 (NULL 直接返回)
 * @param[out] dsc  预解码句柄 (已非 NULL 表示加载过, 复用不重复申请)
 * @param[in]  path 文件系统路径 (预解码失败时回退给解码器, 保证画面不缺失)
 * @note 用于背景/指针等高频重绘图片, 避免每帧进 LVGL 图片解码器
 */
static void hmi_img_load_and_set(lv_obj_t *img, lv_img_dsc_t **dsc, const char *path)
{
    /* 图片 PSRAM 预加载/复用/回退策略统一由 app_ui_optimize_api 实现 */
    (void)app_ui_optimize_img_set_src(img, dsc, path);
}

/* one_point_page 页面创建函数: 在parent容器中创建所有控件 */
void one_point_page_create(lv_obj_t * parent)
{
    static lv_grad_dsc_t empty_grad = {0};
    empty_grad.dir = LV_GRAD_DIR_NONE;
    empty_grad.stops_count = 0;

    /* 圆弧纹理是 style arc_img_src(非 lv_img 控件), 需在 create 开头预加载;
       背景/指针在各自 lv_img 控件创建处用 hmi_img_load_and_set */
    (void)app_ui_optimize_img_preload(&s_arc_dsc, "/RES/img_img_halo_496x496.ezip");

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

    /* ===== 控件: ui_image_2 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: image_2 */
    ui_image_2 = lv_img_create(parent);
    lv_obj_set_size(ui_image_2, 800, 469);
    /* ---- 核心属性 ---- */
    hmi_img_load_and_set(ui_image_2, &s_bg_dsc, "/RES/img_bg_RGB32.ezip");
    lv_img_set_zoom(ui_image_2, 256);
    lv_img_set_pivot(ui_image_2, 400, 234);
    lv_img_set_angle(ui_image_2, 0);
    lv_img_set_offset_x(ui_image_2, 0);
    lv_img_set_offset_y(ui_image_2, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_image_2, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_image_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_image_2, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_image_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_image_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_image_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_image_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_image_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_image_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_image_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_image_2, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_image_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_image_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_image_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_image_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_image_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_image_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_image_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_image_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_image_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_image_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_image_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_image_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_image_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_image_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_image_2, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_image_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_image_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_image_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_container_7 ===== */
    /* ---- 基础属性 ---- */
    /* 创建对象: container_7 */
    ui_container_7 = lv_obj_create(parent);
    lv_obj_set_pos(ui_container_7, 0, 415);
    lv_obj_set_size(ui_container_7, 800, 54);
    lv_obj_set_scrollbar_mode(ui_container_7, LV_SCROLLBAR_MODE_OFF);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_container_7, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_container_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_container_7, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_container_7, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_container_7, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_container_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_container_7, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_container_7, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_container_7, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_container_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_container_7, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_container_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_container_7, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_container_7, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_container_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_container_7, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_container_7, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_container_7, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_container_7, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_container_7, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_container_7, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_container_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_container_7, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_container_7, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_container_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_container_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_container_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_time_text ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: time_text */
    ui_time_text = lv_label_create(ui_container_7);
    lv_obj_set_pos(ui_time_text, -15, -15);
    lv_obj_set_size(ui_time_text, 77, 36);
    lv_label_set_text(ui_time_text, "12:12");
    lv_label_set_long_mode(ui_time_text, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_time_text, 0);
    lv_label_set_text_sel_end(ui_time_text, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_time_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_time_text, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_time_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_time_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_time_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_time_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_time_text, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_time_text, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_time_text, font_montserratMedium_32, "montserratMedium", 32);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_time_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_time_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_time_text, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_time_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_time_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_time_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_time_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_time_text, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_led_1 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: led_1 */
    ui_led_1 = lv_img_create(ui_container_7);
    lv_obj_set_pos(ui_led_1, 173, -10);
    lv_obj_set_size(ui_led_1, 37, 31);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_led_1, "/RES/img_img_icon_2x_0.ezip");
    lv_img_set_zoom(ui_led_1, 256);
    lv_img_set_pivot(ui_led_1, 18, 15);
    lv_img_set_angle(ui_led_1, 0);
    lv_img_set_offset_x(ui_led_1, 0);
    lv_img_set_offset_y(ui_led_1, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_led_1, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_led_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_led_1, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_led_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_led_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_led_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_led_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_led_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_led_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_led_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_led_1, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_led_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_led_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_led_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_led_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_led_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_led_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_led_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_led_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_led_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_led_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_led_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_led_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_led_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_led_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_led_1, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_led_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_led_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_led_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_led_2 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: led_2 */
    ui_led_2 = lv_img_create(ui_container_7);
    lv_obj_set_pos(ui_led_2, 235, -10);
    lv_obj_set_size(ui_led_2, 52, 31);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_led_2, "/RES/img_img_icon_2x_1.ezip");
    lv_img_set_zoom(ui_led_2, 256);
    lv_img_set_pivot(ui_led_2, 26, 15);
    lv_img_set_angle(ui_led_2, 0);
    lv_img_set_offset_x(ui_led_2, 0);
    lv_img_set_offset_y(ui_led_2, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_led_2, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_led_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_led_2, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_led_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_led_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_led_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_led_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_led_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_led_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_led_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_led_2, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_led_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_led_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_led_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_led_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_led_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_led_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_led_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_led_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_led_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_led_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_led_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_led_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_led_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_led_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_led_2, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_led_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_led_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_led_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_led_3 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: led_3 */
    ui_led_3 = lv_img_create(ui_container_7);
    lv_obj_set_pos(ui_led_3, 304, -10);
    lv_obj_set_size(ui_led_3, 32, 31);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_led_3, "/RES/img_img_icon_2x_2.ezip");
    lv_img_set_zoom(ui_led_3, 256);
    lv_img_set_pivot(ui_led_3, 16, 15);
    lv_img_set_angle(ui_led_3, 0);
    lv_img_set_offset_x(ui_led_3, 0);
    lv_img_set_offset_y(ui_led_3, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_led_3, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_led_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_led_3, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_led_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_led_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_led_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_led_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_led_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_led_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_led_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_led_3, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_led_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_led_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_led_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_led_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_led_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_led_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_led_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_led_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_led_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_led_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_led_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_led_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_led_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_led_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_led_3, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_led_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_led_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_led_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_led_3_copy1 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: led_3_copy1 */
    ui_led_3_copy1 = lv_img_create(ui_container_7);
    lv_obj_set_pos(ui_led_3_copy1, 378, -10);
    lv_obj_set_size(ui_led_3_copy1, 24, 31);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_led_3_copy1, "/RES/img_img_icon_2x_3.ezip");
    lv_img_set_zoom(ui_led_3_copy1, 256);
    lv_img_set_pivot(ui_led_3_copy1, 12, 15);
    lv_img_set_angle(ui_led_3_copy1, 0);
    lv_img_set_offset_x(ui_led_3_copy1, 0);
    lv_img_set_offset_y(ui_led_3_copy1, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_led_3_copy1, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_led_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_led_3_copy1, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_led_3_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_led_3_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_led_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_led_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_led_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_led_3_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_led_3_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_led_3_copy1, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_led_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_led_3_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_led_3_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_led_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_led_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_led_3_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_led_3_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_led_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_led_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_led_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_led_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_led_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_led_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_led_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_led_3_copy1, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_led_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_led_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_led_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_led_3_copy1_copy1 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: led_3_copy1_copy1 */
    ui_led_3_copy1_copy1 = lv_img_create(ui_container_7);
    lv_obj_set_pos(ui_led_3_copy1_copy1, 430, -10);
    lv_obj_set_size(ui_led_3_copy1_copy1, 32, 31);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_led_3_copy1_copy1, "/RES/img_img_icon_2x_4.ezip");
    lv_img_set_zoom(ui_led_3_copy1_copy1, 256);
    lv_img_set_pivot(ui_led_3_copy1_copy1, 16, 15);
    lv_img_set_angle(ui_led_3_copy1_copy1, 0);
    lv_img_set_offset_x(ui_led_3_copy1_copy1, 0);
    lv_img_set_offset_y(ui_led_3_copy1_copy1, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_led_3_copy1_copy1, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_led_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_led_3_copy1_copy1, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_led_3_copy1_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_led_3_copy1_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_led_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_led_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_led_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_led_3_copy1_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_led_3_copy1_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_led_3_copy1_copy1, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_led_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_led_3_copy1_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_led_3_copy1_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_led_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_led_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_led_3_copy1_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_led_3_copy1_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_led_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_led_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_led_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_led_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_led_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_led_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_led_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_led_3_copy1_copy1, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_led_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_led_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_led_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_led_3_copy1_copy1_copy1 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: led_3_copy1_copy1_copy1 */
    ui_led_3_copy1_copy1_copy1 = lv_img_create(ui_container_7);
    lv_obj_set_pos(ui_led_3_copy1_copy1_copy1, 490, -10);
    lv_obj_set_size(ui_led_3_copy1_copy1_copy1, 27, 31);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_led_3_copy1_copy1_copy1, "/RES/img_img_icon_2x_5.ezip");
    lv_img_set_zoom(ui_led_3_copy1_copy1_copy1, 256);
    lv_img_set_pivot(ui_led_3_copy1_copy1_copy1, 13, 15);
    lv_img_set_angle(ui_led_3_copy1_copy1_copy1, 0);
    lv_img_set_offset_x(ui_led_3_copy1_copy1_copy1, 0);
    lv_img_set_offset_y(ui_led_3_copy1_copy1_copy1, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_led_3_copy1_copy1_copy1, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_led_3_copy1_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_led_3_copy1_copy1_copy1, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_led_3_copy1_copy1_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_led_3_copy1_copy1_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_led_3_copy1_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_led_3_copy1_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_led_3_copy1_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_led_3_copy1_copy1_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_led_3_copy1_copy1_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_led_3_copy1_copy1_copy1, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_led_3_copy1_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_led_3_copy1_copy1_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_led_3_copy1_copy1_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_led_3_copy1_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_led_3_copy1_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_led_3_copy1_copy1_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_led_3_copy1_copy1_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_led_3_copy1_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_led_3_copy1_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_led_3_copy1_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_led_3_copy1_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_led_3_copy1_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_led_3_copy1_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_led_3_copy1_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_led_3_copy1_copy1_copy1, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_led_3_copy1_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_led_3_copy1_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_led_3_copy1_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_label_3 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: label_3 */
    ui_label_3 = app_ui_optimize_txtimg_create(ui_container_7);
    lv_obj_set_pos(ui_label_3, 532, -11);
    lv_obj_set_size(ui_label_3, 94, 32);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_label_3, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_label_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_label_3, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_label_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_label_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_label_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_label_3, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_label_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_label_3, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_label_3, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_label_3, font_montserratMedium_32, "montserratMedium", 32);
    app_ui_optimize_txtimg_set_text(ui_label_3, "ODO:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_label_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_label_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_label_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_label_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_label_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_label_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_label_3, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_label_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_label_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_label_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_label_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_label_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_label_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_label_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_label_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_label_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_label_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_label_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_label_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_label_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_label_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_label_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_label_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_label_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_label_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_label_3, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_label_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_label_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_label_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_label_3_copy1 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: label_3_copy1 */
    ui_label_3_copy1 = lv_label_create(ui_container_7);
    lv_obj_set_pos(ui_label_3_copy1, 626, -5);
    lv_obj_set_size(ui_label_3_copy1, 94, 27);
    lv_label_set_text(ui_label_3_copy1, "999999");
    lv_label_set_long_mode(ui_label_3_copy1, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_label_3_copy1, 0);
    lv_label_set_text_sel_end(ui_label_3_copy1, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_label_3_copy1, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_label_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_label_3_copy1, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_label_3_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_label_3_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_label_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_label_3_copy1, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_label_3_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_label_3_copy1, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_label_3_copy1, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_label_3_copy1, font_montserratMedium_24, "montserratMedium", 24);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_label_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_label_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_label_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_label_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_label_3_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_label_3_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_label_3_copy1, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_label_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_label_3_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_label_3_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_label_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_label_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_label_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_label_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_label_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_label_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_label_3_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_label_3_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_label_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_label_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_label_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_label_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_label_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_label_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_label_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_label_3_copy1, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_label_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_label_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_label_3_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_label_3_copy1_copy1 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: label_3_copy1_copy1 */
    ui_label_3_copy1_copy1 = app_ui_optimize_txtimg_create(ui_container_7);
    lv_obj_set_pos(ui_label_3_copy1_copy1, 718, -5);
    lv_obj_set_size(ui_label_3_copy1_copy1, 47, 24);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_label_3_copy1_copy1, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_label_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_label_3_copy1_copy1, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_label_3_copy1_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_label_3_copy1_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_label_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_label_3_copy1_copy1, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_label_3_copy1_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_label_3_copy1_copy1, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_label_3_copy1_copy1, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_label_3_copy1_copy1, font_montserratMedium_24, "montserratMedium", 24);
    app_ui_optimize_txtimg_set_text(ui_label_3_copy1_copy1, "km");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_label_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_label_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_label_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_label_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_label_3_copy1_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_label_3_copy1_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_label_3_copy1_copy1, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_label_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_label_3_copy1_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_label_3_copy1_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_label_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_label_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_label_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_label_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_label_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_label_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_label_3_copy1_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_label_3_copy1_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_label_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_label_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_label_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_label_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_label_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_label_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_label_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_label_3_copy1_copy1, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_label_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_label_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_label_3_copy1_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_trip_a ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: trip_a */
    ui_trip_a = app_ui_optimize_txtimg_create(parent);
    lv_obj_set_pos(ui_trip_a, 14, 379);
    lv_obj_set_size(ui_trip_a, 96, 26);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_trip_a, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_trip_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_trip_a, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_trip_a, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_trip_a, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_trip_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_trip_a, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_trip_a, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_trip_a, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_trip_a, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_trip_a, font_montserratMedium_24, "montserratMedium", 24);
    app_ui_optimize_txtimg_set_text(ui_trip_a, "TRAP A:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_trip_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_trip_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_trip_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_trip_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_trip_a, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_trip_a, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_trip_a, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_trip_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_trip_a, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_trip_a, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_trip_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_trip_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_trip_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_trip_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_trip_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_trip_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_trip_a, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_trip_a, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_trip_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_trip_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_trip_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_trip_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_trip_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_trip_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_trip_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_trip_a, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_trip_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_trip_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_trip_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_trip_a_text ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: trip_a_text */
    ui_trip_a_text = lv_label_create(parent);
    lv_obj_set_pos(ui_trip_a_text, 110, 379);
    lv_obj_set_size(ui_trip_a_text, 78, 26);
    lv_label_set_text(ui_trip_a_text, "99999");
    lv_label_set_long_mode(ui_trip_a_text, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_trip_a_text, 0);
    lv_label_set_text_sel_end(ui_trip_a_text, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_trip_a_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_trip_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_trip_a_text, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_trip_a_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_trip_a_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_trip_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_trip_a_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_trip_a_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_trip_a_text, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_trip_a_text, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_trip_a_text, font_montserratMedium_24, "montserratMedium", 24);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_trip_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_trip_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_trip_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_trip_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_trip_a_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_trip_a_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_trip_a_text, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_trip_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_trip_a_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_trip_a_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_trip_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_trip_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_trip_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_trip_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_trip_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_trip_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_trip_a_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_trip_a_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_trip_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_trip_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_trip_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_trip_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_trip_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_trip_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_trip_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_trip_a_text, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_trip_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_trip_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_trip_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_trip_a_unit ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: trip_a_unit */
    ui_trip_a_unit = app_ui_optimize_txtimg_create(parent);
    lv_obj_set_pos(ui_trip_a_unit, 188, 379);
    lv_obj_set_size(ui_trip_a_unit, 44, 26);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_trip_a_unit, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_trip_a_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_trip_a_unit, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_trip_a_unit, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_trip_a_unit, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_trip_a_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_trip_a_unit, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_trip_a_unit, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_trip_a_unit, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_trip_a_unit, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_trip_a_unit, font_montserratMedium_24, "montserratMedium", 24);
    app_ui_optimize_txtimg_set_text(ui_trip_a_unit, "km");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_trip_a_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_trip_a_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_trip_a_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_trip_a_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_trip_a_unit, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_trip_a_unit, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_trip_a_unit, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_trip_a_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_trip_a_unit, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_trip_a_unit, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_trip_a_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_trip_a_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_trip_a_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_trip_a_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_trip_a_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_trip_a_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_trip_a_unit, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_trip_a_unit, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_trip_a_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_trip_a_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_trip_a_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_trip_a_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_trip_a_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_trip_a_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_trip_a_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_trip_a_unit, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_trip_a_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_trip_a_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_trip_a_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_trip_b ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: trip_b */
    ui_trip_b = app_ui_optimize_txtimg_create(parent);
    lv_obj_set_pos(ui_trip_b, 569, 381);
    lv_obj_set_size(ui_trip_b, 96, 26);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_trip_b, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_trip_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_trip_b, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_trip_b, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_trip_b, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_trip_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_trip_b, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_trip_b, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_trip_b, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_trip_b, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_trip_b, font_montserratMedium_24, "montserratMedium", 24);
    app_ui_optimize_txtimg_set_text(ui_trip_b, "TRAP B:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_trip_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_trip_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_trip_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_trip_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_trip_b, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_trip_b, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_trip_b, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_trip_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_trip_b, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_trip_b, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_trip_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_trip_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_trip_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_trip_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_trip_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_trip_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_trip_b, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_trip_b, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_trip_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_trip_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_trip_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_trip_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_trip_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_trip_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_trip_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_trip_b, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_trip_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_trip_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_trip_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_trip_b_text ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: trip_b_text */
    ui_trip_b_text = lv_label_create(parent);
    lv_obj_set_pos(ui_trip_b_text, 665, 381);
    lv_obj_set_size(ui_trip_b_text, 78, 26);
    lv_label_set_text(ui_trip_b_text, "99999");
    lv_label_set_long_mode(ui_trip_b_text, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_trip_b_text, 0);
    lv_label_set_text_sel_end(ui_trip_b_text, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_trip_b_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_trip_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_trip_b_text, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_trip_b_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_trip_b_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_trip_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_trip_b_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_trip_b_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_trip_b_text, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_trip_b_text, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_trip_b_text, font_montserratMedium_24, "montserratMedium", 24);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_trip_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_trip_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_trip_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_trip_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_trip_b_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_trip_b_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_trip_b_text, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_trip_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_trip_b_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_trip_b_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_trip_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_trip_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_trip_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_trip_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_trip_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_trip_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_trip_b_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_trip_b_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_trip_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_trip_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_trip_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_trip_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_trip_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_trip_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_trip_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_trip_b_text, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_trip_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_trip_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_trip_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_trip_b_unit ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: trip_b_unit */
    ui_trip_b_unit = app_ui_optimize_txtimg_create(parent);
    lv_obj_set_pos(ui_trip_b_unit, 743, 381);
    lv_obj_set_size(ui_trip_b_unit, 44, 26);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_trip_b_unit, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_trip_b_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_trip_b_unit, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_trip_b_unit, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_trip_b_unit, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_trip_b_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_trip_b_unit, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_trip_b_unit, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_trip_b_unit, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_trip_b_unit, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_trip_b_unit, font_montserratMedium_24, "montserratMedium", 24);
    app_ui_optimize_txtimg_set_text(ui_trip_b_unit, "km");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_trip_b_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_trip_b_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_trip_b_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_trip_b_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_trip_b_unit, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_trip_b_unit, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_trip_b_unit, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_trip_b_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_trip_b_unit, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_trip_b_unit, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_trip_b_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_trip_b_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_trip_b_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_trip_b_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_trip_b_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_trip_b_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_trip_b_unit, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_trip_b_unit, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_trip_b_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_trip_b_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_trip_b_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_trip_b_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_trip_b_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_trip_b_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_trip_b_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_trip_b_unit, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_trip_b_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_trip_b_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_trip_b_unit, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_left_led ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: left_led */
    ui_left_led = lv_img_create(parent);
    lv_obj_set_pos(ui_left_led, 70, 8);
    lv_obj_set_size(ui_left_led, 55, 39);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_left_led, "/RES/img_img_left_2x.ezip");
    lv_img_set_zoom(ui_left_led, 256);
    lv_img_set_pivot(ui_left_led, 27, 19);
    lv_img_set_angle(ui_left_led, 0);
    lv_img_set_offset_x(ui_left_led, 0);
    lv_img_set_offset_y(ui_left_led, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_left_led, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_left_led, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_left_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_left_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_left_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_left_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_left_led, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_left_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_left_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_left_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_left_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_left_led, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_right_led ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: right_led */
    ui_right_led = lv_img_create(parent);
    lv_obj_set_pos(ui_right_led, 679, 9);
    lv_obj_set_size(ui_right_led, 55, 39);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_right_led, "/RES/img_img_right_2x.ezip");
    lv_img_set_zoom(ui_right_led, 256);
    lv_img_set_pivot(ui_right_led, 27, 19);
    lv_img_set_angle(ui_right_led, 0);
    lv_img_set_offset_x(ui_right_led, 0);
    lv_img_set_offset_y(ui_right_led, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_right_led, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_right_led, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_right_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_right_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_right_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_right_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_right_led, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_right_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_right_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_right_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_right_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_right_led, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_long_led ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: long_led */
    ui_long_led = lv_img_create(parent);
    lv_obj_set_pos(ui_long_led, 165, 16);
    lv_obj_set_size(ui_long_led, 42, 23);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_long_led, "/RES/img_img_high_beam_2x.ezip");
    lv_img_set_zoom(ui_long_led, 256);
    lv_img_set_pivot(ui_long_led, 21, 11);
    lv_img_set_angle(ui_long_led, 0);
    lv_img_set_offset_x(ui_long_led, 0);
    lv_img_set_offset_y(ui_long_led, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_long_led, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_long_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_long_led, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_long_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_long_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_long_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_long_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_long_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_long_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_long_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_long_led, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_long_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_long_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_long_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_long_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_long_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_long_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_long_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_long_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_long_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_long_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_long_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_long_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_long_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_long_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_long_led, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_long_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_long_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_long_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_short_led ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: short_led */
    ui_short_led = lv_img_create(parent);
    lv_obj_set_pos(ui_short_led, 598, 17);
    lv_obj_set_size(ui_short_led, 42, 27);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_short_led, "/RES/img_img_dipped_headlight_2x.ezip");
    lv_img_set_zoom(ui_short_led, 256);
    lv_img_set_pivot(ui_short_led, 21, 13);
    lv_img_set_angle(ui_short_led, 0);
    lv_img_set_offset_x(ui_short_led, 0);
    lv_img_set_offset_y(ui_short_led, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_short_led, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_short_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_short_led, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_short_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_short_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_short_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_short_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_short_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_short_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_short_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_short_led, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_short_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_short_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_short_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_short_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_short_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_short_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_short_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_short_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_short_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_short_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_short_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_short_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_short_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_short_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_short_led, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_short_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_short_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_short_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_open_led ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: open_led */
    ui_open_led = lv_img_create(parent);
    lv_obj_set_pos(ui_open_led, 278, 18);
    lv_obj_set_size(ui_open_led, 34, 19);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_open_led, "/RES/img_img_corridor_lamp_2x.ezip");
    lv_img_set_zoom(ui_open_led, 256);
    lv_img_set_pivot(ui_open_led, 17, 9);
    lv_img_set_angle(ui_open_led, 0);
    lv_img_set_offset_x(ui_open_led, 0);
    lv_img_set_offset_y(ui_open_led, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_open_led, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_open_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_open_led, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_open_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_open_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_open_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_open_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_open_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_open_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_open_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_open_led, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_open_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_open_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_open_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_open_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_open_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_open_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_open_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_open_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_open_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_open_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_open_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_open_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_open_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_open_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_open_led, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_open_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_open_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_open_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_waring_led ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: waring_led */
    ui_waring_led = lv_img_create(parent);
    lv_obj_set_pos(ui_waring_led, 389, 8);
    lv_obj_set_size(ui_waring_led, 27, 20);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_waring_led, "/RES/img_img_brake_lights_2x.ezip");
    lv_img_set_zoom(ui_waring_led, 256);
    lv_img_set_pivot(ui_waring_led, 13, 10);
    lv_img_set_angle(ui_waring_led, 0);
    lv_img_set_offset_x(ui_waring_led, 0);
    lv_img_set_offset_y(ui_waring_led, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_waring_led, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_waring_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_waring_led, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_waring_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_waring_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_waring_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_waring_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_waring_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_waring_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_waring_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_waring_led, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_waring_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_waring_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_waring_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_waring_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_waring_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_waring_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_waring_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_waring_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_waring_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_waring_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_waring_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_waring_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_waring_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_waring_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_waring_led, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_waring_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_waring_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_waring_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_red_led ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: red_led */
    ui_red_led = lv_img_create(parent);
    lv_obj_set_pos(ui_red_led, 494, 21);
    lv_obj_set_size(ui_red_led, 26, 20);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_red_led, "/RES/img_img_fog_lamps_2x.ezip");
    lv_img_set_zoom(ui_red_led, 256);
    lv_img_set_pivot(ui_red_led, 13, 10);
    lv_img_set_angle(ui_red_led, 0);
    lv_img_set_offset_x(ui_red_led, 0);
    lv_img_set_offset_y(ui_red_led, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_red_led, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_red_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_red_led, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_red_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_red_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_red_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_red_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_red_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_red_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_red_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_red_led, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_red_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_red_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_red_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_red_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_red_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_red_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_red_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_red_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_red_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_red_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_red_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_red_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_red_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_red_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_red_led, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_red_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_red_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_red_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_oil_0 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: oil_0 */
    ui_oil_0 = lv_img_create(parent);
    lv_obj_set_pos(ui_oil_0, 665, 87);
    lv_obj_set_size(ui_oil_0, 116, 290);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_oil_0, "/RES/img_img_oil_mass_0_2x.ezip");
    lv_img_set_zoom(ui_oil_0, 256);
    lv_img_set_pivot(ui_oil_0, 58, 145);
    lv_img_set_angle(ui_oil_0, 0);
    lv_img_set_offset_x(ui_oil_0, 0);
    lv_img_set_offset_y(ui_oil_0, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_oil_0, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_oil_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_oil_0, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_oil_0, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_oil_0, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_oil_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_oil_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_oil_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_oil_0, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_oil_0, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_oil_0, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_oil_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_oil_0, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_oil_0, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_oil_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_oil_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_oil_0, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_oil_0, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_oil_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_oil_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_oil_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_oil_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_oil_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_oil_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_oil_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_oil_0, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_oil_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_oil_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_oil_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_oil_1 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: oil_1 */
    ui_oil_1 = lv_img_create(parent);
    lv_obj_set_pos(ui_oil_1, 665, 87);
    lv_obj_set_size(ui_oil_1, 116, 290);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_oil_1, "/RES/img_img_oil_mass_1_2x.ezip");
    lv_img_set_zoom(ui_oil_1, 256);
    lv_img_set_pivot(ui_oil_1, 58, 145);
    lv_img_set_angle(ui_oil_1, 0);
    lv_img_set_offset_x(ui_oil_1, 0);
    lv_img_set_offset_y(ui_oil_1, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_oil_1, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_oil_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_oil_1, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_oil_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_oil_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_oil_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_oil_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_oil_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_oil_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_oil_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_oil_1, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_oil_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_oil_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_oil_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_oil_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_oil_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_oil_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_oil_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_oil_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_oil_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_oil_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_oil_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_oil_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_oil_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_oil_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_oil_1, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_oil_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_oil_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_oil_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_oil_2 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: oil_2 */
    ui_oil_2 = lv_img_create(parent);
    lv_obj_set_pos(ui_oil_2, 665, 90);
    lv_obj_set_size(ui_oil_2, 116, 290);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_oil_2, "/RES/img_img_oil_mass_2_2x.ezip");
    lv_img_set_zoom(ui_oil_2, 256);
    lv_img_set_pivot(ui_oil_2, 58, 145);
    lv_img_set_angle(ui_oil_2, 0);
    lv_img_set_offset_x(ui_oil_2, 0);
    lv_img_set_offset_y(ui_oil_2, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_oil_2, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_oil_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_oil_2, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_oil_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_oil_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_oil_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_oil_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_oil_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_oil_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_oil_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_oil_2, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_oil_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_oil_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_oil_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_oil_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_oil_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_oil_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_oil_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_oil_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_oil_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_oil_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_oil_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_oil_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_oil_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_oil_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_oil_2, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_oil_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_oil_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_oil_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_oil_3 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: oil_3 */
    ui_oil_3 = lv_img_create(parent);
    lv_obj_set_pos(ui_oil_3, 665, 87);
    lv_obj_set_size(ui_oil_3, 116, 290);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_oil_3, "/RES/img_img_oil_mass_3_2x.ezip");
    lv_img_set_zoom(ui_oil_3, 256);
    lv_img_set_pivot(ui_oil_3, 58, 145);
    lv_img_set_angle(ui_oil_3, 0);
    lv_img_set_offset_x(ui_oil_3, 0);
    lv_img_set_offset_y(ui_oil_3, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_oil_3, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_oil_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_oil_3, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_oil_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_oil_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_oil_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_oil_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_oil_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_oil_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_oil_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_oil_3, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_oil_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_oil_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_oil_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_oil_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_oil_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_oil_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_oil_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_oil_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_oil_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_oil_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_oil_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_oil_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_oil_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_oil_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_oil_3, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_oil_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_oil_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_oil_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_oil_4 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: oil_4 */
    ui_oil_4 = lv_img_create(parent);
    lv_obj_set_pos(ui_oil_4, 665, 87);
    lv_obj_set_size(ui_oil_4, 116, 290);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_oil_4, "/RES/img_img_oil_mass_4_2x.ezip");
    lv_img_set_zoom(ui_oil_4, 256);
    lv_img_set_pivot(ui_oil_4, 58, 145);
    lv_img_set_angle(ui_oil_4, 0);
    lv_img_set_offset_x(ui_oil_4, 0);
    lv_img_set_offset_y(ui_oil_4, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_oil_4, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_oil_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_oil_4, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_oil_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_oil_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_oil_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_oil_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_oil_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_oil_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_oil_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_oil_4, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_oil_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_oil_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_oil_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_oil_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_oil_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_oil_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_oil_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_oil_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_oil_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_oil_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_oil_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_oil_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_oil_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_oil_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_oil_4, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_oil_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_oil_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_oil_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_oil_5 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: oil_5 */
    ui_oil_5 = lv_img_create(parent);
    lv_obj_set_pos(ui_oil_5, 665, 87);
    lv_obj_set_size(ui_oil_5, 116, 290);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_oil_5, "/RES/img_img_oil_mass_5_2x.ezip");
    lv_img_set_zoom(ui_oil_5, 256);
    lv_img_set_pivot(ui_oil_5, 58, 145);
    lv_img_set_angle(ui_oil_5, 0);
    lv_img_set_offset_x(ui_oil_5, 0);
    lv_img_set_offset_y(ui_oil_5, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_oil_5, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_oil_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_oil_5, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_oil_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_oil_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_oil_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_oil_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_oil_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_oil_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_oil_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_oil_5, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_oil_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_oil_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_oil_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_oil_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_oil_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_oil_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_oil_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_oil_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_oil_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_oil_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_oil_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_oil_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_oil_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_oil_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_oil_5, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_oil_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_oil_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_oil_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_oil_6 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: oil_6 */
    ui_oil_6 = lv_img_create(parent);
    lv_obj_set_pos(ui_oil_6, 665, 83);
    lv_obj_set_size(ui_oil_6, 116, 290);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_oil_6, "/RES/img_img_oil_mass_6_2x.ezip");
    lv_img_set_zoom(ui_oil_6, 256);
    lv_img_set_pivot(ui_oil_6, 58, 145);
    lv_img_set_angle(ui_oil_6, 0);
    lv_img_set_offset_x(ui_oil_6, 0);
    lv_img_set_offset_y(ui_oil_6, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_oil_6, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_oil_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_oil_6, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_oil_6, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_oil_6, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_oil_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_oil_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_oil_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_oil_6, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_oil_6, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_oil_6, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_oil_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_oil_6, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_oil_6, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_oil_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_oil_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_oil_6, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_oil_6, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_oil_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_oil_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_oil_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_oil_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_oil_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_oil_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_oil_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_oil_6, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_oil_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_oil_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_oil_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_oil_7 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: oil_7 */
    ui_oil_7 = lv_img_create(parent);
    lv_obj_set_pos(ui_oil_7, 665, 83);
    lv_obj_set_size(ui_oil_7, 116, 290);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_oil_7, "/RES/img_img_oil_mass_7_2x.ezip");
    lv_img_set_zoom(ui_oil_7, 256);
    lv_img_set_pivot(ui_oil_7, 58, 145);
    lv_img_set_angle(ui_oil_7, 0);
    lv_img_set_offset_x(ui_oil_7, 0);
    lv_img_set_offset_y(ui_oil_7, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_oil_7, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_oil_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_oil_7, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_oil_7, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_oil_7, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_oil_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_oil_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_oil_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_oil_7, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_oil_7, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_oil_7, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_oil_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_oil_7, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_oil_7, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_oil_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_oil_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_oil_7, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_oil_7, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_oil_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_oil_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_oil_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_oil_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_oil_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_oil_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_oil_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_oil_7, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_oil_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_oil_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_oil_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_oil_8 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: oil_8 */
    ui_oil_8 = lv_img_create(parent);
    lv_obj_set_pos(ui_oil_8, 665, 83);
    lv_obj_set_size(ui_oil_8, 116, 290);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_oil_8, "/RES/img_img_oil_mass_8_2x.ezip");
    lv_img_set_zoom(ui_oil_8, 256);
    lv_img_set_pivot(ui_oil_8, 58, 145);
    lv_img_set_angle(ui_oil_8, 0);
    lv_img_set_offset_x(ui_oil_8, 0);
    lv_img_set_offset_y(ui_oil_8, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_oil_8, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_oil_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_oil_8, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_oil_8, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_oil_8, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_oil_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_oil_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_oil_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_oil_8, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_oil_8, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_oil_8, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_oil_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_oil_8, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_oil_8, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_oil_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_oil_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_oil_8, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_oil_8, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_oil_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_oil_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_oil_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_oil_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_oil_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_oil_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_oil_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_oil_8, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_oil_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_oil_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_oil_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_oil_9 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: oil_9 */
    ui_oil_9 = lv_img_create(parent);
    lv_obj_set_pos(ui_oil_9, 665, 83);
    lv_obj_set_size(ui_oil_9, 116, 290);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_oil_9, "/RES/img_img_oil_mass_9_2x.ezip");
    lv_img_set_zoom(ui_oil_9, 256);
    lv_img_set_pivot(ui_oil_9, 58, 145);
    lv_img_set_angle(ui_oil_9, 0);
    lv_img_set_offset_x(ui_oil_9, 0);
    lv_img_set_offset_y(ui_oil_9, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_oil_9, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_oil_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_oil_9, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_oil_9, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_oil_9, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_oil_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_oil_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_oil_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_oil_9, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_oil_9, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_oil_9, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_oil_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_oil_9, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_oil_9, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_oil_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_oil_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_oil_9, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_oil_9, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_oil_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_oil_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_oil_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_oil_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_oil_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_oil_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_oil_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_oil_9, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_oil_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_oil_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_oil_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_oil_10 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: oil_10 */
    ui_oil_10 = lv_img_create(parent);
    lv_obj_set_pos(ui_oil_10, 665, 83);
    lv_obj_set_size(ui_oil_10, 116, 290);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_oil_10, "/RES/img_img_oil_mass_10_2x.ezip");
    lv_img_set_zoom(ui_oil_10, 256);
    lv_img_set_pivot(ui_oil_10, 58, 145);
    lv_img_set_angle(ui_oil_10, 0);
    lv_img_set_offset_x(ui_oil_10, 0);
    lv_img_set_offset_y(ui_oil_10, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_oil_10, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_oil_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_oil_10, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_oil_10, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_oil_10, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_oil_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_oil_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_oil_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_oil_10, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_oil_10, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_oil_10, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_oil_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_oil_10, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_oil_10, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_oil_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_oil_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_oil_10, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_oil_10, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_oil_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_oil_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_oil_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_oil_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_oil_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_oil_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_oil_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_oil_10, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_oil_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_oil_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_oil_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_oil_led_w ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: oil_led_w */
    ui_oil_led_w = lv_img_create(parent);
    lv_obj_set_pos(ui_oil_led_w, 651, 188);
    lv_obj_set_size(ui_oil_led_w, 20, 31);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_oil_led_w, "/RES/img_img_oil_consumption_2x.ezip");
    lv_img_set_zoom(ui_oil_led_w, 256);
    lv_img_set_pivot(ui_oil_led_w, 10, 15);
    lv_img_set_angle(ui_oil_led_w, 0);
    lv_img_set_offset_x(ui_oil_led_w, 0);
    lv_img_set_offset_y(ui_oil_led_w, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_oil_led_w, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_oil_led_w, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_oil_led_w, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_oil_led_w, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_oil_led_w, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_oil_led_w, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_oil_led_w, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_oil_led_w, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_oil_led_w, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_oil_led_w, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_oil_led_w, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_oil_led_w, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_oil_led_w, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_oil_led_w, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_oil_led_w, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_oil_led_w, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_oil_led_w, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_oil_led_w, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_oil_led_w, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_oil_led_w, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_oil_led_w, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_oil_led_w, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_oil_led_w, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_oil_led_w, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_oil_led_w, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_oil_led_w, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_oil_led_w, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_oil_led_w, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_oil_led_w, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_oil_w_text ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: oil__w_text */
    ui_oil_w_text = lv_label_create(parent);
    lv_obj_set_pos(ui_oil_w_text, 636, 215);
    lv_obj_set_size(ui_oil_w_text, 70, 26);
    lv_label_set_text(ui_oil_w_text, "100%\n");
    lv_label_set_long_mode(ui_oil_w_text, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_oil_w_text, 0);
    lv_label_set_text_sel_end(ui_oil_w_text, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_oil_w_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_oil_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_oil_w_text, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_oil_w_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_oil_w_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_oil_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_oil_w_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_oil_w_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_oil_w_text, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_oil_w_text, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_oil_w_text, font_montserratMedium_24, "montserratMedium", 24);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_oil_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_oil_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_oil_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_oil_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_oil_w_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_oil_w_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_oil_w_text, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_oil_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_oil_w_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_oil_w_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_oil_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_oil_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_oil_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_oil_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_oil_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_oil_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_oil_w_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_oil_w_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_oil_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_oil_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_oil_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_oil_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_oil_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_oil_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_oil_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_oil_w_text, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_oil_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_oil_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_oil_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_image_8 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: image_8 */
    ui_image_8 = lv_img_create(parent);
    lv_obj_set_pos(ui_image_8, 32, 81);
    lv_obj_set_size(ui_image_8, 93, 106);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_image_8, "/RES/img_img_water_temp_0_2x.ezip");
    lv_img_set_zoom(ui_image_8, 256);
    lv_img_set_pivot(ui_image_8, 46, 53);
    lv_img_set_angle(ui_image_8, 0);
    lv_img_set_offset_x(ui_image_8, 0);
    lv_img_set_offset_y(ui_image_8, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_image_8, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_image_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_image_8, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_image_8, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_image_8, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_image_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_image_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_image_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_image_8, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_image_8, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_image_8, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_image_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_image_8, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_image_8, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_image_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_image_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_image_8, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_image_8, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_image_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_image_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_image_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_image_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_image_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_image_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_image_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_image_8, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_image_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_image_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_image_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_image_9 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: image_9 */
    ui_image_9 = lv_img_create(parent);
    lv_obj_set_pos(ui_image_9, 32, 191);
    lv_obj_set_size(ui_image_9, 102, 171);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_image_9, "/RES/img_img_rotate_speed_0_2x.ezip");
    lv_img_set_zoom(ui_image_9, 256);
    lv_img_set_pivot(ui_image_9, 51, 85);
    lv_img_set_angle(ui_image_9, 0);
    lv_img_set_offset_x(ui_image_9, 0);
    lv_img_set_offset_y(ui_image_9, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_image_9, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_image_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_image_9, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_image_9, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_image_9, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_image_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_image_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_image_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_image_9, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_image_9, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_image_9, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_image_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_image_9, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_image_9, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_image_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_image_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_image_9, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_image_9, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_image_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_image_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_image_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_image_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_image_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_image_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_image_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_image_9, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_image_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_image_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_image_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_warter_1 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: warter_1 */
    ui_warter_1 = lv_img_create(parent);
    lv_obj_set_pos(ui_warter_1, 32, 81);
    lv_obj_set_size(ui_warter_1, 93, 106);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_warter_1, "/RES/img_img_water_temp_1_2x.ezip");
    lv_img_set_zoom(ui_warter_1, 256);
    lv_img_set_pivot(ui_warter_1, 46, 53);
    lv_img_set_angle(ui_warter_1, 0);
    lv_img_set_offset_x(ui_warter_1, 0);
    lv_img_set_offset_y(ui_warter_1, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_warter_1, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_warter_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_warter_1, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_warter_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_warter_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_warter_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_warter_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_warter_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_warter_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_warter_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_warter_1, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_warter_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_warter_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_warter_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_warter_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_warter_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_warter_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_warter_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_warter_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_warter_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_warter_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_warter_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_warter_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_warter_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_warter_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_warter_1, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_warter_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_warter_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_warter_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_warter_2 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: warter_2 */
    ui_warter_2 = lv_img_create(parent);
    lv_obj_set_pos(ui_warter_2, 32, 81);
    lv_obj_set_size(ui_warter_2, 93, 106);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_warter_2, "/RES/img_img_water_temp_2_2x.ezip");
    lv_img_set_zoom(ui_warter_2, 256);
    lv_img_set_pivot(ui_warter_2, 46, 53);
    lv_img_set_angle(ui_warter_2, 0);
    lv_img_set_offset_x(ui_warter_2, 0);
    lv_img_set_offset_y(ui_warter_2, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_warter_2, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_warter_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_warter_2, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_warter_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_warter_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_warter_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_warter_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_warter_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_warter_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_warter_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_warter_2, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_warter_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_warter_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_warter_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_warter_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_warter_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_warter_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_warter_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_warter_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_warter_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_warter_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_warter_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_warter_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_warter_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_warter_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_warter_2, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_warter_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_warter_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_warter_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_warter_3 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: warter_3 */
    ui_warter_3 = lv_img_create(parent);
    lv_obj_set_pos(ui_warter_3, 32, 81);
    lv_obj_set_size(ui_warter_3, 93, 106);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_warter_3, "/RES/img_img_water_temp_3_2x.ezip");
    lv_img_set_zoom(ui_warter_3, 256);
    lv_img_set_pivot(ui_warter_3, 46, 53);
    lv_img_set_angle(ui_warter_3, 0);
    lv_img_set_offset_x(ui_warter_3, 0);
    lv_img_set_offset_y(ui_warter_3, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_warter_3, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_warter_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_warter_3, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_warter_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_warter_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_warter_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_warter_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_warter_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_warter_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_warter_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_warter_3, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_warter_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_warter_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_warter_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_warter_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_warter_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_warter_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_warter_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_warter_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_warter_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_warter_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_warter_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_warter_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_warter_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_warter_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_warter_3, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_warter_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_warter_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_warter_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_warter_4 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: warter_4 */
    ui_warter_4 = lv_img_create(parent);
    lv_obj_set_pos(ui_warter_4, 32, 81);
    lv_obj_set_size(ui_warter_4, 93, 106);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_warter_4, "/RES/img_img_water_temp_4_2x.ezip");
    lv_img_set_zoom(ui_warter_4, 256);
    lv_img_set_pivot(ui_warter_4, 46, 53);
    lv_img_set_angle(ui_warter_4, 0);
    lv_img_set_offset_x(ui_warter_4, 0);
    lv_img_set_offset_y(ui_warter_4, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_warter_4, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_warter_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_warter_4, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_warter_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_warter_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_warter_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_warter_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_warter_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_warter_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_warter_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_warter_4, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_warter_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_warter_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_warter_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_warter_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_warter_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_warter_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_warter_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_warter_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_warter_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_warter_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_warter_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_warter_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_warter_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_warter_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_warter_4, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_warter_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_warter_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_warter_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_warter_5 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: warter_5 */
    ui_warter_5 = lv_img_create(parent);
    lv_obj_set_pos(ui_warter_5, 32, 81);
    lv_obj_set_size(ui_warter_5, 93, 106);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_warter_5, "/RES/img_img_water_temp_5_2x.ezip");
    lv_img_set_zoom(ui_warter_5, 256);
    lv_img_set_pivot(ui_warter_5, 46, 53);
    lv_img_set_angle(ui_warter_5, 0);
    lv_img_set_offset_x(ui_warter_5, 0);
    lv_img_set_offset_y(ui_warter_5, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_warter_5, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_warter_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_warter_5, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_warter_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_warter_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_warter_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_warter_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_warter_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_warter_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_warter_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_warter_5, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_warter_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_warter_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_warter_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_warter_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_warter_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_warter_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_warter_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_warter_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_warter_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_warter_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_warter_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_warter_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_warter_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_warter_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_warter_5, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_warter_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_warter_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_warter_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_warter_6 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: warter_6 */
    ui_warter_6 = lv_img_create(parent);
    lv_obj_set_pos(ui_warter_6, 32, 81);
    lv_obj_set_size(ui_warter_6, 93, 106);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_warter_6, "/RES/img_img_water_temp_6_2x.ezip");
    lv_img_set_zoom(ui_warter_6, 256);
    lv_img_set_pivot(ui_warter_6, 46, 53);
    lv_img_set_angle(ui_warter_6, 0);
    lv_img_set_offset_x(ui_warter_6, 0);
    lv_img_set_offset_y(ui_warter_6, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_warter_6, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_warter_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_warter_6, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_warter_6, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_warter_6, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_warter_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_warter_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_warter_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_warter_6, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_warter_6, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_warter_6, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_warter_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_warter_6, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_warter_6, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_warter_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_warter_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_warter_6, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_warter_6, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_warter_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_warter_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_warter_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_warter_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_warter_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_warter_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_warter_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_warter_6, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_warter_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_warter_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_warter_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_warter_7 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: warter_7 */
    ui_warter_7 = lv_img_create(parent);
    lv_obj_set_pos(ui_warter_7, 32, 81);
    lv_obj_set_size(ui_warter_7, 93, 106);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_warter_7, "/RES/img_img_water_temp_7_2x.ezip");
    lv_img_set_zoom(ui_warter_7, 256);
    lv_img_set_pivot(ui_warter_7, 46, 53);
    lv_img_set_angle(ui_warter_7, 0);
    lv_img_set_offset_x(ui_warter_7, 0);
    lv_img_set_offset_y(ui_warter_7, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_warter_7, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_warter_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_warter_7, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_warter_7, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_warter_7, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_warter_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_warter_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_warter_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_warter_7, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_warter_7, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_warter_7, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_warter_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_warter_7, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_warter_7, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_warter_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_warter_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_warter_7, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_warter_7, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_warter_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_warter_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_warter_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_warter_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_warter_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_warter_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_warter_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_warter_7, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_warter_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_warter_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_warter_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_warter_8 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: warter_8 */
    ui_warter_8 = lv_img_create(parent);
    lv_obj_set_pos(ui_warter_8, 32, 81);
    lv_obj_set_size(ui_warter_8, 93, 106);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_warter_8, "/RES/img_img_water_temp_8_2x.ezip");
    lv_img_set_zoom(ui_warter_8, 256);
    lv_img_set_pivot(ui_warter_8, 46, 53);
    lv_img_set_angle(ui_warter_8, 0);
    lv_img_set_offset_x(ui_warter_8, 0);
    lv_img_set_offset_y(ui_warter_8, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_warter_8, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_warter_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_warter_8, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_warter_8, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_warter_8, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_warter_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_warter_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_warter_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_warter_8, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_warter_8, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_warter_8, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_warter_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_warter_8, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_warter_8, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_warter_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_warter_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_warter_8, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_warter_8, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_warter_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_warter_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_warter_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_warter_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_warter_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_warter_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_warter_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_warter_8, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_warter_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_warter_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_warter_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_warter_9 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: warter_9 */
    ui_warter_9 = lv_img_create(parent);
    lv_obj_set_pos(ui_warter_9, 32, 81);
    lv_obj_set_size(ui_warter_9, 93, 106);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_warter_9, "/RES/img_img_water_temp_9_2x.ezip");
    lv_img_set_zoom(ui_warter_9, 256);
    lv_img_set_pivot(ui_warter_9, 46, 53);
    lv_img_set_angle(ui_warter_9, 0);
    lv_img_set_offset_x(ui_warter_9, 0);
    lv_img_set_offset_y(ui_warter_9, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_warter_9, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_warter_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_warter_9, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_warter_9, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_warter_9, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_warter_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_warter_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_warter_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_warter_9, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_warter_9, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_warter_9, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_warter_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_warter_9, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_warter_9, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_warter_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_warter_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_warter_9, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_warter_9, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_warter_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_warter_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_warter_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_warter_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_warter_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_warter_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_warter_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_warter_9, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_warter_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_warter_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_warter_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_warter_10 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: warter_10 */
    ui_warter_10 = lv_img_create(parent);
    lv_obj_set_pos(ui_warter_10, 32, 81);
    lv_obj_set_size(ui_warter_10, 93, 106);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_warter_10, "/RES/img_img_water_temp_10_2x.ezip");
    lv_img_set_zoom(ui_warter_10, 256);
    lv_img_set_pivot(ui_warter_10, 46, 53);
    lv_img_set_angle(ui_warter_10, 0);
    lv_img_set_offset_x(ui_warter_10, 0);
    lv_img_set_offset_y(ui_warter_10, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_warter_10, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_warter_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_warter_10, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_warter_10, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_warter_10, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_warter_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_warter_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_warter_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_warter_10, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_warter_10, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_warter_10, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_warter_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_warter_10, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_warter_10, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_warter_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_warter_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_warter_10, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_warter_10, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_warter_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_warter_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_warter_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_warter_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_warter_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_warter_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_warter_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_warter_10, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_warter_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_warter_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_warter_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_image_10 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: image_10 */
    ui_image_10 = lv_img_create(parent);
    lv_obj_set_pos(ui_image_10, 113, 119);
    lv_obj_set_size(ui_image_10, 23, 31);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_image_10, "/RES/img_img_icon_2x_6.ezip");
    lv_img_set_zoom(ui_image_10, 256);
    lv_img_set_pivot(ui_image_10, 11, 15);
    lv_img_set_angle(ui_image_10, 0);
    lv_img_set_offset_x(ui_image_10, 0);
    lv_img_set_offset_y(ui_image_10, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_image_10, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_image_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_image_10, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_image_10, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_image_10, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_image_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_image_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_image_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_image_10, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_image_10, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_image_10, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_image_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_image_10, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_image_10, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_image_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_image_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_image_10, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_image_10, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_image_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_image_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_image_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_image_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_image_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_image_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_image_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_image_10, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_image_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_image_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_image_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_water_w_text ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: water_w_text */
    ui_water_w_text = lv_label_create(parent);
    lv_obj_set_pos(ui_water_w_text, 98, 142);
    lv_obj_set_size(ui_water_w_text, 67, 26);
    lv_label_set_text(ui_water_w_text, "100℃\n");
    lv_label_set_long_mode(ui_water_w_text, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_water_w_text, 0);
    lv_label_set_text_sel_end(ui_water_w_text, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_water_w_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_water_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_water_w_text, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_water_w_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_water_w_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_water_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_water_w_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_water_w_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_water_w_text, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_water_w_text, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_water_w_text, font_ARIALUNI_24, "ARIALUNI", 24);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_water_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_water_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_water_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_water_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_water_w_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_water_w_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_water_w_text, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_water_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_water_w_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_water_w_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_water_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_water_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_water_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_water_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_water_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_water_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_water_w_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_water_w_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_water_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_water_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_water_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_water_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_water_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_water_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_water_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_water_w_text, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_water_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_water_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_water_w_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_rpm_0 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: rpm_0 */
    ui_rpm_0 = lv_img_create(parent);
    lv_obj_set_pos(ui_rpm_0, 33, 191);
    lv_obj_set_size(ui_rpm_0, 102, 171);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_rpm_0, "/RES/img_img_rotate_speed_2_2x.ezip");
    lv_img_set_zoom(ui_rpm_0, 256);
    lv_img_set_pivot(ui_rpm_0, 51, 85);
    lv_img_set_angle(ui_rpm_0, 0);
    lv_img_set_offset_x(ui_rpm_0, 0);
    lv_img_set_offset_y(ui_rpm_0, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_rpm_0, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_rpm_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_rpm_0, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_rpm_0, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_rpm_0, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_rpm_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_rpm_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_rpm_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_rpm_0, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_rpm_0, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_rpm_0, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_rpm_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_rpm_0, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_rpm_0, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_rpm_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_rpm_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_rpm_0, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_rpm_0, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_rpm_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_rpm_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_rpm_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_rpm_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_rpm_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_rpm_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_rpm_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_rpm_0, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_rpm_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_rpm_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_rpm_0, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_rpm_1 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: rpm_1 */
    ui_rpm_1 = lv_img_create(parent);
    lv_obj_set_pos(ui_rpm_1, 32, 191);
    lv_obj_set_size(ui_rpm_1, 102, 171);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_rpm_1, "/RES/img_img_rotate_speed_3_2x.ezip");
    lv_img_set_zoom(ui_rpm_1, 256);
    lv_img_set_pivot(ui_rpm_1, 51, 85);
    lv_img_set_angle(ui_rpm_1, 0);
    lv_img_set_offset_x(ui_rpm_1, 0);
    lv_img_set_offset_y(ui_rpm_1, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_rpm_1, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_rpm_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_rpm_1, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_rpm_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_rpm_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_rpm_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_rpm_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_rpm_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_rpm_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_rpm_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_rpm_1, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_rpm_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_rpm_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_rpm_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_rpm_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_rpm_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_rpm_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_rpm_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_rpm_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_rpm_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_rpm_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_rpm_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_rpm_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_rpm_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_rpm_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_rpm_1, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_rpm_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_rpm_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_rpm_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_rpm_2 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: rpm_2 */
    ui_rpm_2 = lv_img_create(parent);
    lv_obj_set_pos(ui_rpm_2, 30, 191);
    lv_obj_set_size(ui_rpm_2, 102, 171);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_rpm_2, "/RES/img_img_rotate_speed_4_2x.ezip");
    lv_img_set_zoom(ui_rpm_2, 256);
    lv_img_set_pivot(ui_rpm_2, 51, 85);
    lv_img_set_angle(ui_rpm_2, 0);
    lv_img_set_offset_x(ui_rpm_2, 0);
    lv_img_set_offset_y(ui_rpm_2, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_rpm_2, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_rpm_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_rpm_2, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_rpm_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_rpm_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_rpm_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_rpm_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_rpm_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_rpm_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_rpm_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_rpm_2, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_rpm_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_rpm_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_rpm_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_rpm_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_rpm_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_rpm_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_rpm_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_rpm_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_rpm_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_rpm_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_rpm_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_rpm_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_rpm_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_rpm_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_rpm_2, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_rpm_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_rpm_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_rpm_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_rpm_3 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: rpm_3 */
    ui_rpm_3 = lv_img_create(parent);
    lv_obj_set_pos(ui_rpm_3, 28, 191);
    lv_obj_set_size(ui_rpm_3, 102, 171);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_rpm_3, "/RES/img_img_rotate_speed_5_2x.ezip");
    lv_img_set_zoom(ui_rpm_3, 256);
    lv_img_set_pivot(ui_rpm_3, 51, 85);
    lv_img_set_angle(ui_rpm_3, 0);
    lv_img_set_offset_x(ui_rpm_3, 0);
    lv_img_set_offset_y(ui_rpm_3, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_rpm_3, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_rpm_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_rpm_3, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_rpm_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_rpm_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_rpm_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_rpm_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_rpm_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_rpm_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_rpm_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_rpm_3, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_rpm_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_rpm_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_rpm_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_rpm_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_rpm_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_rpm_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_rpm_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_rpm_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_rpm_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_rpm_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_rpm_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_rpm_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_rpm_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_rpm_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_rpm_3, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_rpm_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_rpm_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_rpm_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_rpm_4 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: rpm_4 */
    ui_rpm_4 = lv_img_create(parent);
    lv_obj_set_pos(ui_rpm_4, 28, 191);
    lv_obj_set_size(ui_rpm_4, 102, 171);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_rpm_4, "/RES/img_img_rotate_speed_6_2x.ezip");
    lv_img_set_zoom(ui_rpm_4, 256);
    lv_img_set_pivot(ui_rpm_4, 51, 85);
    lv_img_set_angle(ui_rpm_4, 0);
    lv_img_set_offset_x(ui_rpm_4, 0);
    lv_img_set_offset_y(ui_rpm_4, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_rpm_4, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_rpm_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_rpm_4, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_rpm_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_rpm_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_rpm_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_rpm_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_rpm_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_rpm_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_rpm_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_rpm_4, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_rpm_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_rpm_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_rpm_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_rpm_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_rpm_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_rpm_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_rpm_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_rpm_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_rpm_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_rpm_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_rpm_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_rpm_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_rpm_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_rpm_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_rpm_4, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_rpm_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_rpm_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_rpm_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_rpm_5 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: rpm_5 */
    ui_rpm_5 = lv_img_create(parent);
    lv_obj_set_pos(ui_rpm_5, 28, 191);
    lv_obj_set_size(ui_rpm_5, 102, 171);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_rpm_5, "/RES/img_img_rotate_speed_7_2x.ezip");
    lv_img_set_zoom(ui_rpm_5, 256);
    lv_img_set_pivot(ui_rpm_5, 51, 85);
    lv_img_set_angle(ui_rpm_5, 0);
    lv_img_set_offset_x(ui_rpm_5, 0);
    lv_img_set_offset_y(ui_rpm_5, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_rpm_5, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_rpm_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_rpm_5, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_rpm_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_rpm_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_rpm_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_rpm_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_rpm_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_rpm_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_rpm_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_rpm_5, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_rpm_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_rpm_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_rpm_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_rpm_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_rpm_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_rpm_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_rpm_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_rpm_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_rpm_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_rpm_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_rpm_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_rpm_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_rpm_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_rpm_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_rpm_5, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_rpm_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_rpm_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_rpm_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_rpm_6 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: rpm_6 */
    ui_rpm_6 = lv_img_create(parent);
    lv_obj_set_pos(ui_rpm_6, 28, 191);
    lv_obj_set_size(ui_rpm_6, 102, 171);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_rpm_6, "/RES/img_img_rotate_speed_8_2x.ezip");
    lv_img_set_zoom(ui_rpm_6, 256);
    lv_img_set_pivot(ui_rpm_6, 51, 85);
    lv_img_set_angle(ui_rpm_6, 0);
    lv_img_set_offset_x(ui_rpm_6, 0);
    lv_img_set_offset_y(ui_rpm_6, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_rpm_6, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_rpm_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_rpm_6, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_rpm_6, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_rpm_6, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_rpm_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_rpm_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_rpm_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_rpm_6, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_rpm_6, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_rpm_6, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_rpm_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_rpm_6, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_rpm_6, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_rpm_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_rpm_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_rpm_6, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_rpm_6, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_rpm_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_rpm_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_rpm_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_rpm_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_rpm_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_rpm_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_rpm_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_rpm_6, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_rpm_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_rpm_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_rpm_6, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_rpm_7 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: rpm_7 */
    ui_rpm_7 = lv_img_create(parent);
    lv_obj_set_pos(ui_rpm_7, 28, 191);
    lv_obj_set_size(ui_rpm_7, 102, 171);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_rpm_7, "/RES/img_img_rotate_speed_9_2x.ezip");
    lv_img_set_zoom(ui_rpm_7, 256);
    lv_img_set_pivot(ui_rpm_7, 51, 85);
    lv_img_set_angle(ui_rpm_7, 0);
    lv_img_set_offset_x(ui_rpm_7, 0);
    lv_img_set_offset_y(ui_rpm_7, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_rpm_7, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_rpm_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_rpm_7, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_rpm_7, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_rpm_7, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_rpm_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_rpm_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_rpm_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_rpm_7, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_rpm_7, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_rpm_7, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_rpm_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_rpm_7, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_rpm_7, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_rpm_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_rpm_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_rpm_7, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_rpm_7, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_rpm_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_rpm_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_rpm_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_rpm_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_rpm_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_rpm_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_rpm_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_rpm_7, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_rpm_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_rpm_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_rpm_7, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_rpm_8 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: rpm_8 */
    ui_rpm_8 = lv_img_create(parent);
    lv_obj_set_pos(ui_rpm_8, 28, 191);
    lv_obj_set_size(ui_rpm_8, 102, 171);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_rpm_8, "/RES/img_img_rotate_speed_10_2x.ezip");
    lv_img_set_zoom(ui_rpm_8, 256);
    lv_img_set_pivot(ui_rpm_8, 51, 85);
    lv_img_set_angle(ui_rpm_8, 0);
    lv_img_set_offset_x(ui_rpm_8, 0);
    lv_img_set_offset_y(ui_rpm_8, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_rpm_8, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_rpm_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_rpm_8, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_rpm_8, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_rpm_8, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_rpm_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_rpm_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_rpm_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_rpm_8, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_rpm_8, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_rpm_8, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_rpm_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_rpm_8, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_rpm_8, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_rpm_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_rpm_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_rpm_8, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_rpm_8, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_rpm_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_rpm_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_rpm_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_rpm_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_rpm_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_rpm_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_rpm_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_rpm_8, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_rpm_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_rpm_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_rpm_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_rpm_9 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: rpm_9 */
    ui_rpm_9 = lv_img_create(parent);
    lv_obj_set_pos(ui_rpm_9, 28, 191);
    lv_obj_set_size(ui_rpm_9, 102, 171);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_rpm_9, "/RES/img_img_rotate_speed_11_2x.ezip");
    lv_img_set_zoom(ui_rpm_9, 256);
    lv_img_set_pivot(ui_rpm_9, 51, 85);
    lv_img_set_angle(ui_rpm_9, 0);
    lv_img_set_offset_x(ui_rpm_9, 0);
    lv_img_set_offset_y(ui_rpm_9, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_rpm_9, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_rpm_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_rpm_9, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_rpm_9, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_rpm_9, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_rpm_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_rpm_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_rpm_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_rpm_9, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_rpm_9, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_rpm_9, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_rpm_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_rpm_9, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_rpm_9, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_rpm_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_rpm_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_rpm_9, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_rpm_9, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_rpm_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_rpm_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_rpm_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_rpm_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_rpm_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_rpm_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_rpm_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_rpm_9, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_rpm_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_rpm_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_rpm_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_rpm_10 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: rpm_10 */
    ui_rpm_10 = lv_img_create(parent);
    lv_obj_set_pos(ui_rpm_10, 28, 191);
    lv_obj_set_size(ui_rpm_10, 102, 171);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_rpm_10, "/RES/img_img_rotate_speed_12_2x.ezip");
    lv_img_set_zoom(ui_rpm_10, 256);
    lv_img_set_pivot(ui_rpm_10, 51, 85);
    lv_img_set_angle(ui_rpm_10, 0);
    lv_img_set_offset_x(ui_rpm_10, 0);
    lv_img_set_offset_y(ui_rpm_10, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_rpm_10, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_rpm_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_rpm_10, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_rpm_10, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_rpm_10, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_rpm_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_rpm_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_rpm_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_rpm_10, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_rpm_10, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_rpm_10, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_rpm_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_rpm_10, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_rpm_10, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_rpm_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_rpm_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_rpm_10, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_rpm_10, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_rpm_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_rpm_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_rpm_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_rpm_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_rpm_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_rpm_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_rpm_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_rpm_10, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_rpm_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_rpm_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_rpm_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_rpm_text ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: rpm_text */
    ui_rpm_text = lv_label_create(parent);
    lv_obj_set_pos(ui_rpm_text, 98, 264);
    lv_obj_set_size(ui_rpm_text, 89, 19);
    lv_label_set_text(ui_rpm_text, "X1000r/min\n");
    lv_label_set_long_mode(ui_rpm_text, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_rpm_text, 0);
    lv_label_set_text_sel_end(ui_rpm_text, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_rpm_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_rpm_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_rpm_text, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_rpm_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_rpm_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_rpm_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_rpm_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_rpm_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_rpm_text, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_rpm_text, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_rpm_text, font_ARIALUNI_16, "ARIALUNI", 16);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_rpm_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_rpm_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_rpm_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_rpm_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_rpm_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_rpm_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_rpm_text, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_rpm_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_rpm_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_rpm_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_rpm_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_rpm_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_rpm_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_rpm_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_rpm_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_rpm_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_rpm_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_rpm_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_rpm_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_rpm_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_rpm_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_rpm_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_rpm_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_rpm_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_rpm_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_rpm_text, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_rpm_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_rpm_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_rpm_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_image_39 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: image_39 */
    ui_image_39 = lv_img_create(parent);
    lv_obj_set_pos(ui_image_39, 378, 152);
    lv_obj_set_size(ui_image_39, 46, 275);
    /* ---- 核心属性 ---- */
    hmi_img_load_and_set(ui_image_39, &s_ptr_dsc, "/RES/img_img_pointer_55.bin");
    lv_img_set_zoom(ui_image_39, 256);
    lv_img_set_pivot(ui_image_39, 23, 85);
    lv_img_set_angle(ui_image_39, 900);
    lv_img_set_offset_x(ui_image_39, 0);
    lv_img_set_offset_y(ui_image_39, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_image_39, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_image_39, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_image_39, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_image_39, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_image_39, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_image_39, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_image_39, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_image_39, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_image_39, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_image_39, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_image_39, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_image_39, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_image_39, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_image_39, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_image_39, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_image_39, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_image_39, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_image_39, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_image_39, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_image_39, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_image_39, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_image_39, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_image_39, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_image_39, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_image_39, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_image_39, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_image_39, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_image_39, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_image_39, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_arc_3 ===== */
    /* ---- 基础属性 ---- */
    /* 创建圆弧: arc_3 */
    ui_arc_3 = lv_arc_create(parent);
    lv_obj_set_pos(ui_arc_3, 202, 39);
    lv_obj_set_size(ui_arc_3, 400, 400);
    /* ---- 核心属性 ---- */
    lv_arc_set_range(ui_arc_3, 600, 3000);
    lv_arc_set_value(ui_arc_3, 900);
    lv_arc_set_rotation(ui_arc_3, 0);
    lv_arc_set_bg_angles(ui_arc_3, 150, 30);
    lv_arc_set_mode(ui_arc_3, LV_ARC_MODE_NORMAL);
    lv_arc_set_change_rate(ui_arc_3, 720);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_arc_3, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_arc_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_arc_3, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_arc_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_arc_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_arc_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_arc_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_arc_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_arc_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_arc_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_arc_3, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_arc_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_arc_3, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_arc_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_arc_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_arc_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_arc_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_arc_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_arc_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_arc_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_arc_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_arc_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_arc_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_arc_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_arc_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_arc_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_arc_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_arc_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_arc_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_arc_3, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_arc_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_arc_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_arc_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 曲线 ---- */
    lv_obj_set_style_arc_width(ui_arc_3, 12, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_arc_color(ui_arc_3, lv_color_hex(0xE0E0E0), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_arc_opa(ui_arc_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_arc_rounded(ui_arc_3, true, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_arc_img_src(ui_arc_3, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [INDICATOR][DEFAULT] 曲线 ---- */
    lv_obj_set_style_arc_width(ui_arc_3, 90, LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_set_style_arc_color(ui_arc_3, lv_color_hex(0xFFFFFF), LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_set_style_arc_opa(ui_arc_3, 255, LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_set_style_arc_rounded(ui_arc_3, false, LV_PART_INDICATOR | LV_STATE_DEFAULT);
    if (s_arc_dsc != NULL) lv_obj_set_style_arc_img_src(ui_arc_3, s_arc_dsc, LV_PART_INDICATOR | LV_STATE_DEFAULT);
    /* ---- [KNOB][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_arc_3, lv_color_hex(0xFF0000), LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_arc_3, 0, LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_arc_3, NULL, LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_arc_3, 255, LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_arc_3, lv_color_hex(0x000000), LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_arc_3, 0, LV_PART_KNOB | LV_STATE_DEFAULT);
    /* ---- [KNOB][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_arc_3, 0, LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_arc_3, 0, LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_arc_3, 0, LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_arc_3, 0, LV_PART_KNOB | LV_STATE_DEFAULT);

    /* ===== 控件: ui_one_point_cpu_ctr ===== */
    /* ---- 基础属性 ---- */
    /* 创建对象: one_point_cpu_ctr */
    ui_one_point_cpu_ctr = lv_obj_create(parent);
    lv_obj_set_pos(ui_one_point_cpu_ctr, 334, 350);
    lv_obj_set_size(ui_one_point_cpu_ctr, 145, 83);
    lv_obj_set_scrollbar_mode(ui_one_point_cpu_ctr, LV_SCROLLBAR_MODE_OFF);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_one_point_cpu_ctr, lv_color_hex(0xFF0000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_one_point_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_one_point_cpu_ctr, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_one_point_cpu_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_one_point_cpu_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_one_point_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_one_point_cpu_ctr, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_one_point_cpu_ctr, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_one_point_cpu_ctr, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_one_point_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_one_point_cpu_ctr, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_one_point_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_one_point_cpu_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_one_point_cpu_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_one_point_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_one_point_cpu_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_one_point_cpu_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_one_point_cpu_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_one_point_cpu_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_one_point_cpu_ctr, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_one_point_cpu_ctr, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_one_point_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_one_point_cpu_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_one_point_cpu_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_one_point_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_one_point_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_one_point_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_one_point_fps ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: one_point__fps */
    ui_one_point_fps = app_ui_optimize_txtimg_create(ui_one_point_cpu_ctr);
    lv_obj_set_pos(ui_one_point_fps, -7, -11);
    lv_obj_set_size(ui_one_point_fps, 52, 31);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_one_point_fps, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_one_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_one_point_fps, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_one_point_fps, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_one_point_fps, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_one_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_one_point_fps, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_one_point_fps, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_one_point_fps, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_one_point_fps, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_one_point_fps, font_arial_24, "arial", 24);
    app_ui_optimize_txtimg_set_text(ui_one_point_fps, "fps:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_one_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_one_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_one_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_one_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_one_point_fps, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_one_point_fps, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_one_point_fps, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_one_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_one_point_fps, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_one_point_fps, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_one_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_one_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_one_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_one_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_one_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_one_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_one_point_fps, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_one_point_fps, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_one_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_one_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_one_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_one_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_one_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_one_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_one_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_one_point_fps, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_one_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_one_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_one_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_one_point_cpu ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: one_point__cpu */
    ui_one_point_cpu = app_ui_optimize_txtimg_create(ui_one_point_cpu_ctr);
    lv_obj_set_pos(ui_one_point_cpu, -12, 20);
    lv_obj_set_size(ui_one_point_cpu, 52, 31);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_one_point_cpu, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_one_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_one_point_cpu, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_one_point_cpu, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_one_point_cpu, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_one_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_one_point_cpu, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_one_point_cpu, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_one_point_cpu, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_one_point_cpu, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_one_point_cpu, font_arial_24, "arial", 24);
    app_ui_optimize_txtimg_set_text(ui_one_point_cpu, "cpu:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_one_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_one_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_one_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_one_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_one_point_cpu, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_one_point_cpu, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_one_point_cpu, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_one_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_one_point_cpu, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_one_point_cpu, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_one_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_one_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_one_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_one_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_one_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_one_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_one_point_cpu, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_one_point_cpu, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_one_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_one_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_one_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_one_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_one_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_one_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_one_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_one_point_cpu, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_one_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_one_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_one_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_one_point_fps_text ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: one_point__fps_text */
    ui_one_point_fps_text = lv_label_create(ui_one_point_cpu_ctr);
    lv_obj_set_pos(ui_one_point_fps_text, 45, -11);
    lv_obj_set_size(ui_one_point_fps_text, 63, 31);
    lv_label_set_text(ui_one_point_fps_text, "100%");
    lv_label_set_long_mode(ui_one_point_fps_text, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_one_point_fps_text, 0);
    lv_label_set_text_sel_end(ui_one_point_fps_text, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_one_point_fps_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_one_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_one_point_fps_text, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_one_point_fps_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_one_point_fps_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_one_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_one_point_fps_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_one_point_fps_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_one_point_fps_text, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_one_point_fps_text, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_one_point_fps_text, font_arial_24, "arial", 24);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_one_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_one_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_one_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_one_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_one_point_fps_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_one_point_fps_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_one_point_fps_text, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_one_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_one_point_fps_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_one_point_fps_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_one_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_one_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_one_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_one_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_one_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_one_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_one_point_fps_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_one_point_fps_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_one_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_one_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_one_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_one_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_one_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_one_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_one_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_one_point_fps_text, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_one_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_one_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_one_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_one_point_cpu_text ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: one_point__cpu_text */
    ui_one_point_cpu_text = lv_label_create(ui_one_point_cpu_ctr);
    lv_obj_set_pos(ui_one_point_cpu_text, 45, 20);
    lv_obj_set_size(ui_one_point_cpu_text, 63, 31);
    lv_label_set_text(ui_one_point_cpu_text, "100%");
    lv_label_set_long_mode(ui_one_point_cpu_text, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_one_point_cpu_text, 0);
    lv_label_set_text_sel_end(ui_one_point_cpu_text, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_one_point_cpu_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_one_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_one_point_cpu_text, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_one_point_cpu_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_one_point_cpu_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_one_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_one_point_cpu_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_one_point_cpu_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_one_point_cpu_text, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_one_point_cpu_text, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_one_point_cpu_text, font_arial_24, "arial", 24);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_one_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_one_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_one_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_one_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_one_point_cpu_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_one_point_cpu_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_one_point_cpu_text, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_one_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_one_point_cpu_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_one_point_cpu_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_one_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_one_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_one_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_one_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_one_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_one_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_one_point_cpu_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_one_point_cpu_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_one_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_one_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_one_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_one_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_one_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_one_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_one_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_one_point_cpu_text, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_one_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_one_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_one_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ---- 登记控件句柄到页面句柄集合 ---- */
    g_widgets_one_point_page.ui_image_2 = ui_image_2;
    g_widgets_one_point_page.ui_container_7 = ui_container_7;
    g_widgets_one_point_page.ui_time_text = ui_time_text;
    g_widgets_one_point_page.ui_led_1 = ui_led_1;
    g_widgets_one_point_page.ui_led_2 = ui_led_2;
    g_widgets_one_point_page.ui_led_3 = ui_led_3;
    g_widgets_one_point_page.ui_led_3_copy1 = ui_led_3_copy1;
    g_widgets_one_point_page.ui_led_3_copy1_copy1 = ui_led_3_copy1_copy1;
    g_widgets_one_point_page.ui_led_3_copy1_copy1_copy1 = ui_led_3_copy1_copy1_copy1;
    g_widgets_one_point_page.ui_label_3 = ui_label_3;
    g_widgets_one_point_page.ui_label_3_copy1 = ui_label_3_copy1;
    g_widgets_one_point_page.ui_label_3_copy1_copy1 = ui_label_3_copy1_copy1;
    g_widgets_one_point_page.ui_trip_a = ui_trip_a;
    g_widgets_one_point_page.ui_trip_a_text = ui_trip_a_text;
    g_widgets_one_point_page.ui_trip_a_unit = ui_trip_a_unit;
    g_widgets_one_point_page.ui_trip_b = ui_trip_b;
    g_widgets_one_point_page.ui_trip_b_text = ui_trip_b_text;
    g_widgets_one_point_page.ui_trip_b_unit = ui_trip_b_unit;
    g_widgets_one_point_page.ui_left_led = ui_left_led;
    g_widgets_one_point_page.ui_right_led = ui_right_led;
    g_widgets_one_point_page.ui_long_led = ui_long_led;
    g_widgets_one_point_page.ui_short_led = ui_short_led;
    g_widgets_one_point_page.ui_open_led = ui_open_led;
    g_widgets_one_point_page.ui_waring_led = ui_waring_led;
    g_widgets_one_point_page.ui_red_led = ui_red_led;
    g_widgets_one_point_page.ui_oil_0 = ui_oil_0;
    g_widgets_one_point_page.ui_oil_1 = ui_oil_1;
    g_widgets_one_point_page.ui_oil_2 = ui_oil_2;
    g_widgets_one_point_page.ui_oil_3 = ui_oil_3;
    g_widgets_one_point_page.ui_oil_4 = ui_oil_4;
    g_widgets_one_point_page.ui_oil_5 = ui_oil_5;
    g_widgets_one_point_page.ui_oil_6 = ui_oil_6;
    g_widgets_one_point_page.ui_oil_7 = ui_oil_7;
    g_widgets_one_point_page.ui_oil_8 = ui_oil_8;
    g_widgets_one_point_page.ui_oil_9 = ui_oil_9;
    g_widgets_one_point_page.ui_oil_10 = ui_oil_10;
    g_widgets_one_point_page.ui_oil_led_w = ui_oil_led_w;
    g_widgets_one_point_page.ui_oil_w_text = ui_oil_w_text;
    g_widgets_one_point_page.ui_image_8 = ui_image_8;
    g_widgets_one_point_page.ui_image_9 = ui_image_9;
    g_widgets_one_point_page.ui_warter_1 = ui_warter_1;
    g_widgets_one_point_page.ui_warter_2 = ui_warter_2;
    g_widgets_one_point_page.ui_warter_3 = ui_warter_3;
    g_widgets_one_point_page.ui_warter_4 = ui_warter_4;
    g_widgets_one_point_page.ui_warter_5 = ui_warter_5;
    g_widgets_one_point_page.ui_warter_6 = ui_warter_6;
    g_widgets_one_point_page.ui_warter_7 = ui_warter_7;
    g_widgets_one_point_page.ui_warter_8 = ui_warter_8;
    g_widgets_one_point_page.ui_warter_9 = ui_warter_9;
    g_widgets_one_point_page.ui_warter_10 = ui_warter_10;
    g_widgets_one_point_page.ui_image_10 = ui_image_10;
    g_widgets_one_point_page.ui_water_w_text = ui_water_w_text;
    g_widgets_one_point_page.ui_rpm_0 = ui_rpm_0;
    g_widgets_one_point_page.ui_rpm_1 = ui_rpm_1;
    g_widgets_one_point_page.ui_rpm_2 = ui_rpm_2;
    g_widgets_one_point_page.ui_rpm_3 = ui_rpm_3;
    g_widgets_one_point_page.ui_rpm_4 = ui_rpm_4;
    g_widgets_one_point_page.ui_rpm_5 = ui_rpm_5;
    g_widgets_one_point_page.ui_rpm_6 = ui_rpm_6;
    g_widgets_one_point_page.ui_rpm_7 = ui_rpm_7;
    g_widgets_one_point_page.ui_rpm_8 = ui_rpm_8;
    g_widgets_one_point_page.ui_rpm_9 = ui_rpm_9;
    g_widgets_one_point_page.ui_rpm_10 = ui_rpm_10;
    g_widgets_one_point_page.ui_rpm_text = ui_rpm_text;
    g_widgets_one_point_page.ui_image_39 = ui_image_39;
    g_widgets_one_point_page.ui_arc_3 = ui_arc_3;
    g_widgets_one_point_page.ui_one_point_cpu_ctr = ui_one_point_cpu_ctr;
    g_widgets_one_point_page.ui_one_point_fps = ui_one_point_fps;
    g_widgets_one_point_page.ui_one_point_cpu = ui_one_point_cpu;
    g_widgets_one_point_page.ui_one_point_fps_text = ui_one_point_fps_text;
    g_widgets_one_point_page.ui_one_point_cpu_text = ui_one_point_cpu_text;
}

/* one_point_page 页面事件创建函数: 透传当前页容器 parent 给事件聚合初始化函数 */
void one_point_page_event_create(lv_obj_t * parent)
{
    /* 透传当前页容器 parent: 页面级事件需注册在页面容器上 */
    events_init_one_point_page(parent);
}

/* one_point_page 页面事件销毁函数: 接口对称(事件随容器销毁由LVGL自动回收, 无需手动反注册) */
void one_point_page_event_destroy(lv_obj_t * parent)
{
    /* 页面事件通过 lv_obj_add_event_cb 注册在页面容器 parent 上; */
    /* 卸载时 hmi_page_unload 会 lv_obj_del(parent), LVGL 析构自动 lv_event_remove_all 回收事件, 此处无需操作 */
    LV_UNUSED(parent);
    /* 清空本页控件句柄集合, 避免变量联动访问已销毁控件的悬空指针 */
    hmi_widgets_one_point_page_clear();
}
