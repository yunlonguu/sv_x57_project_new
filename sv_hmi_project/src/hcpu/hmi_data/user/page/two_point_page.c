#include "two_point_page.h"
#include "../var/hmi_var.h"
#include "../var/hmi_resource.h"
#include "../var/hmi_widgets.h"
#include "../event/two_point_page_events.h"
#include "../page/hmi_page_manager.h"
#include "../var/hmi_language.h"
#include "../custom/app_ui_optimize_api.h" /* UI 优化公共 API: 图片 PSRAM 预加载 */
#include "common_log.h"

/* ============================================================
 * 预解码图片资源 (app_ui_optimize_img_preload → PSRAM, 绘制走 LV_IMG_SRC_VARIABLE)
 * ============================================================
 * 指针图 / 圆弧纹理每 16ms 随指针扫角重绘。若用文件路径, 每帧都要走
 * LVGL 解码器 (缓存查表 → 解码器 open → 读 flash), 成为帧时间瓶颈。
 * 页面创建时一次性解码成 lv_img_dsc_t 常驻 PSRAM, 左右共用一份。
 */
static lv_img_dsc_t *s_ptr_dsc   = NULL;  /* img_ui_7_11x43.bin    指针 */
static lv_img_dsc_t *s_arc_dsc   = NULL;  /* img_ui_37_226x226.ezip 圆弧纹理 */
static lv_img_dsc_t *s_bg_dsc    = NULL;  /* img_ui_34_800x384.ezip 背景大图 */
static lv_img_dsc_t *s_dial_a_dsc = NULL; /* img_ui_32_226x226.ezip 表盘A (left/right_rpm_b 共用) */
static lv_img_dsc_t *s_dial_b_dsc = NULL; /* img_ui_40_226x226.ezip 表盘B (image_16/copy1 共用) */

/**
 * @brief 预解码一张图到 PSRAM 并设为 lv_img 图源 (移植自老工程 page1.c)
 * @param[in]  img  目标 lv_img 控件 (NULL 直接返回)
 * @param[out] dsc  预解码句柄 (已非 NULL 表示加载过, 复用不重复申请)
 * @param[in]  path 文件系统路径 (预解码失败时回退给解码器, 保证画面不缺失)
 * @note 用于背景/指针/圆弧纹理等高频重绘图片, 避免每帧进 LVGL 图片解码器
 */
static void hmi_img_load_and_set(lv_obj_t *img, lv_img_dsc_t **dsc, const char *path)
{
    /* 图片 PSRAM 预加载/复用/回退策略统一由 app_ui_optimize_api 实现 */
    (void)app_ui_optimize_img_set_src(img, dsc, path);
}

/* two_point_page 页面创建函数: 在parent容器中创建所有控件 */
void two_point_page_create(lv_obj_t * parent)
{
    static lv_grad_dsc_t empty_grad = {0};
    empty_grad.dir = LV_GRAD_DIR_NONE;
    empty_grad.stops_count = 0;

    /* 圆弧纹理是 style arc_img_src(非 lv_img 控件), 需在 create 开头预加载;
       背景/指针在各自 lv_img 控件创建处用 hmi_img_load_and_set */
    (void)app_ui_optimize_img_preload(&s_arc_dsc, "/RES/img_ui_37_226x226.ezip");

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

    /* ===== 控件: ui_main_page ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: main_page */
    ui_main_page = lv_img_create(parent);
    lv_obj_set_pos(ui_main_page, 0, 50);
    lv_obj_set_size(ui_main_page, 800, 384);
    /* ---- 核心属性 ---- */
    hmi_img_load_and_set(ui_main_page, &s_bg_dsc, "/RES/img_ui_34_800x384.ezip");
    lv_img_set_zoom(ui_main_page, 256);
    lv_img_set_pivot(ui_main_page, 400, 192);
    lv_img_set_angle(ui_main_page, 0);
    lv_img_set_offset_x(ui_main_page, 0);
    lv_img_set_offset_y(ui_main_page, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_main_page, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_main_page, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_main_page, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_main_page, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_main_page, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_main_page, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_main_page, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_main_page, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_main_page, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_main_page, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_main_page, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_main_page, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_main_page, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_main_page, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_main_page, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_main_page, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_main_page, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_main_page, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_main_page, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_main_page, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_main_page, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_main_page, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_main_page, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_main_page, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_main_page, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_main_page, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_main_page, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_main_page, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_main_page, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_left_rpm_b ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: left_rpm_b */
    ui_left_rpm_b = lv_img_create(parent);
    lv_obj_set_pos(ui_left_rpm_b, 0, 97);
    lv_obj_set_size(ui_left_rpm_b, 226, 226);
    /* ---- 核心属性 ---- */
    hmi_img_load_and_set(ui_left_rpm_b, &s_dial_a_dsc, "/RES/img_ui_32_226x226.ezip");
    lv_img_set_zoom(ui_left_rpm_b, 256);
    lv_img_set_pivot(ui_left_rpm_b, 113, 113);
    lv_img_set_angle(ui_left_rpm_b, 0);
    lv_img_set_offset_x(ui_left_rpm_b, 0);
    lv_img_set_offset_y(ui_left_rpm_b, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_left_rpm_b, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_left_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_left_rpm_b, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_left_rpm_b, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_left_rpm_b, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_left_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_left_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_left_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_left_rpm_b, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_left_rpm_b, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_left_rpm_b, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_left_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_left_rpm_b, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_left_rpm_b, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_left_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_left_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_left_rpm_b, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_left_rpm_b, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_left_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_left_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_left_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_left_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_left_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_left_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_left_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_left_rpm_b, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_left_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_left_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_left_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_right_rpm_b ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: right_rpm_b */
    ui_right_rpm_b = lv_img_create(parent);
    lv_obj_set_pos(ui_right_rpm_b, 574, 96);
    lv_obj_set_size(ui_right_rpm_b, 226, 226);
    /* ---- 核心属性 ---- */
    hmi_img_load_and_set(ui_right_rpm_b, &s_dial_a_dsc, "/RES/img_ui_32_226x226.ezip");  /* 与左表盘共用 dsc */
    lv_img_set_zoom(ui_right_rpm_b, 256);
    lv_img_set_pivot(ui_right_rpm_b, 113, 113);
    lv_img_set_angle(ui_right_rpm_b, 0);
    lv_img_set_offset_x(ui_right_rpm_b, 0);
    lv_img_set_offset_y(ui_right_rpm_b, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_right_rpm_b, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_right_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_right_rpm_b, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_right_rpm_b, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_right_rpm_b, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_right_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_right_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_right_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_right_rpm_b, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_right_rpm_b, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_right_rpm_b, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_right_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_right_rpm_b, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_right_rpm_b, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_right_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_right_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_right_rpm_b, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_right_rpm_b, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_right_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_right_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_right_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_right_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_right_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_right_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_right_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_right_rpm_b, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_right_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_right_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_right_rpm_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_left_car ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: left_car */
    ui_left_car = lv_img_create(parent);
    lv_obj_set_pos(ui_left_car, 216, 283);
    lv_obj_set_size(ui_left_car, 62, 59);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_left_car, "/RES/img_ui_4_62x59.ezip");
    lv_img_set_zoom(ui_left_car, 256);
    lv_img_set_pivot(ui_left_car, 31, 29);
    lv_img_set_angle(ui_left_car, 0);
    lv_img_set_offset_x(ui_left_car, 0);
    lv_img_set_offset_y(ui_left_car, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_left_car, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_left_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_left_car, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_left_car, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_left_car, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_left_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_left_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_left_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_left_car, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_left_car, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_left_car, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_left_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_left_car, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_left_car, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_left_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_left_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_left_car, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_left_car, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_left_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_left_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_left_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_left_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_left_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_left_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_left_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_left_car, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_left_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_left_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_left_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_right_car ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: right_car */
    ui_right_car = lv_img_create(parent);
    lv_obj_set_pos(ui_right_car, 512, 284);
    lv_obj_set_size(ui_right_car, 62, 59);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_right_car, "/RES/img_ui_42_62x59.ezip");
    lv_img_set_zoom(ui_right_car, 256);
    lv_img_set_pivot(ui_right_car, 31, 29);
    lv_img_set_angle(ui_right_car, 0);
    lv_img_set_offset_x(ui_right_car, 0);
    lv_img_set_offset_y(ui_right_car, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_right_car, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_right_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_right_car, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_right_car, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_right_car, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_right_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_right_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_right_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_right_car, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_right_car, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_right_car, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_right_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_right_car, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_right_car, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_right_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_right_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_right_car, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_right_car, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_right_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_right_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_right_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_right_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_right_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_right_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_right_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_right_car, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_right_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_right_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_right_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_left_arc ===== */
    /* ---- 基础属性 ---- */
    /* 创建圆弧: left_arc_ */
    ui_left_arc = lv_arc_create(parent);
    lv_obj_set_pos(ui_left_arc, 1, 97);
    lv_obj_set_size(ui_left_arc, 226, 226);
    /* ---- 核心属性 ---- */
    lv_arc_set_range(ui_left_arc, 500, 3100);
    lv_arc_set_value(ui_left_arc, 3000);
    lv_arc_set_rotation(ui_left_arc, 360);
    lv_arc_set_bg_angles(ui_left_arc, 140, 40);
    lv_arc_set_mode(ui_left_arc, LV_ARC_MODE_NORMAL);
    lv_arc_set_change_rate(ui_left_arc, 720);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_left_arc, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_left_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_left_arc, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_left_arc, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_left_arc, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_left_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_left_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_left_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_left_arc, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_left_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_left_arc, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_left_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_left_arc, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_left_arc, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_left_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_left_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_left_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_left_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_left_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_left_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_left_arc, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_left_arc, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_left_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_left_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_left_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_left_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_left_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_left_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_left_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_left_arc, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_left_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_left_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_left_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 曲线 ---- */
    lv_obj_set_style_arc_width(ui_left_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_arc_color(ui_left_arc, lv_color_hex(0xE0E0E0), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_arc_opa(ui_left_arc, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_arc_rounded(ui_left_arc, false, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_arc_img_src(ui_left_arc, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [INDICATOR][DEFAULT] 曲线 ---- */
    lv_obj_set_style_arc_width(ui_left_arc, 60, LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_set_style_arc_color(ui_left_arc, lv_color_hex(0x2196F3), LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_set_style_arc_opa(ui_left_arc, 255, LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_set_style_arc_rounded(ui_left_arc, false, LV_PART_INDICATOR | LV_STATE_DEFAULT);
    if (s_arc_dsc != NULL) lv_obj_set_style_arc_img_src(ui_left_arc, s_arc_dsc, LV_PART_INDICATOR | LV_STATE_DEFAULT);
    /* ---- [KNOB][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_left_arc, lv_color_hex(0xFFFFFF), LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_left_arc, 0, LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_left_arc, NULL, LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_left_arc, 255, LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_left_arc, lv_color_hex(0x000000), LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_left_arc, 0, LV_PART_KNOB | LV_STATE_DEFAULT);
    /* ---- [KNOB][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_left_arc, 0, LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_left_arc, 0, LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_left_arc, 0, LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_left_arc, 0, LV_PART_KNOB | LV_STATE_DEFAULT);

    /* ===== 控件: ui_right_arc ===== */
    /* ---- 基础属性 ---- */
    /* 创建圆弧: right_arc_ */
    ui_right_arc = lv_arc_create(parent);
    lv_obj_set_pos(ui_right_arc, 575, 96);
    lv_obj_set_size(ui_right_arc, 226, 226);
    /* ---- 核心属性 ---- */
    lv_arc_set_range(ui_right_arc, 500, 3100);
    lv_arc_set_value(ui_right_arc, 1800);
    lv_arc_set_rotation(ui_right_arc, 360);
    lv_arc_set_bg_angles(ui_right_arc, 140, 40);
    lv_arc_set_mode(ui_right_arc, LV_ARC_MODE_NORMAL);
    lv_arc_set_change_rate(ui_right_arc, 720);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_right_arc, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_right_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_right_arc, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_right_arc, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_right_arc, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_right_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_right_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_right_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_right_arc, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_right_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_right_arc, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_right_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_right_arc, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_right_arc, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_right_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_right_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_right_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_right_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_right_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_right_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_right_arc, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_right_arc, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_right_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_right_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_right_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_right_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_right_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_right_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_right_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_right_arc, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_right_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_right_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_right_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 曲线 ---- */
    lv_obj_set_style_arc_width(ui_right_arc, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_arc_color(ui_right_arc, lv_color_hex(0xE0E0E0), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_arc_opa(ui_right_arc, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_arc_rounded(ui_right_arc, false, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_arc_img_src(ui_right_arc, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [INDICATOR][DEFAULT] 曲线 ---- */
    lv_obj_set_style_arc_width(ui_right_arc, 60, LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_set_style_arc_color(ui_right_arc, lv_color_hex(0x2196F3), LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_set_style_arc_opa(ui_right_arc, 255, LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_set_style_arc_rounded(ui_right_arc, false, LV_PART_INDICATOR | LV_STATE_DEFAULT);
    if (s_arc_dsc != NULL) lv_obj_set_style_arc_img_src(ui_right_arc, s_arc_dsc, LV_PART_INDICATOR | LV_STATE_DEFAULT);
    /* ---- [KNOB][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_right_arc, lv_color_hex(0xFFFFFF), LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_right_arc, 0, LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_right_arc, NULL, LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_right_arc, 255, LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_right_arc, lv_color_hex(0x000000), LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_right_arc, 0, LV_PART_KNOB | LV_STATE_DEFAULT);
    /* ---- [KNOB][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_right_arc, 0, LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_right_arc, 0, LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_right_arc, 0, LV_PART_KNOB | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_right_arc, 0, LV_PART_KNOB | LV_STATE_DEFAULT);

    /* ===== 控件: ui_image_16 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: image_16 */
    ui_image_16 = lv_img_create(parent);
    lv_obj_set_pos(ui_image_16, 0, 97);
    lv_obj_set_size(ui_image_16, 226, 226);
    /* ---- 核心属性 ---- */
    hmi_img_load_and_set(ui_image_16, &s_dial_b_dsc, "/RES/img_ui_40_226x226.ezip");
    lv_img_set_zoom(ui_image_16, 256);
    lv_img_set_pivot(ui_image_16, 113, 113);
    lv_img_set_angle(ui_image_16, 0);
    lv_img_set_offset_x(ui_image_16, 0);
    lv_img_set_offset_y(ui_image_16, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_image_16, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_image_16, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_image_16, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_image_16, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_image_16, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_image_16, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_image_16, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_image_16, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_image_16, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_image_16, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_image_16, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_image_16, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_image_16, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_image_16, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_image_16, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_image_16, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_image_16, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_image_16, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_image_16, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_image_16, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_image_16, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_image_16, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_image_16, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_image_16, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_image_16, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_image_16, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_image_16, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_image_16, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_image_16, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_image_16_copy1 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: image_16_copy1 */
    ui_image_16_copy1 = lv_img_create(parent);
    lv_obj_set_pos(ui_image_16_copy1, 574, 96);
    lv_obj_set_size(ui_image_16_copy1, 226, 226);
    /* ---- 核心属性 ---- */
    hmi_img_load_and_set(ui_image_16_copy1, &s_dial_b_dsc, "/RES/img_ui_40_226x226.ezip");  /* 共用 dsc */
    lv_img_set_zoom(ui_image_16_copy1, 256);
    lv_img_set_pivot(ui_image_16_copy1, 113, 113);
    lv_img_set_angle(ui_image_16_copy1, 0);
    lv_img_set_offset_x(ui_image_16_copy1, 0);
    lv_img_set_offset_y(ui_image_16_copy1, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_image_16_copy1, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_image_16_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_image_16_copy1, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_image_16_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_image_16_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_image_16_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_image_16_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_image_16_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_image_16_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_image_16_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_image_16_copy1, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_image_16_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_image_16_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_image_16_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_image_16_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_image_16_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_image_16_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_image_16_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_image_16_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_image_16_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_image_16_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_image_16_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_image_16_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_image_16_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_image_16_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_image_16_copy1, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_image_16_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_image_16_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_image_16_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_mai_car ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: mai_car */
    ui_mai_car = lv_img_create(parent);
    lv_obj_set_pos(ui_mai_car, 356, 298);
    lv_obj_set_size(ui_mai_car, 83, 146);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_mai_car, "/RES/img_ui_41_83x146.ezip");
    lv_img_set_zoom(ui_mai_car, 256);
    lv_img_set_pivot(ui_mai_car, 41, 73);
    lv_img_set_angle(ui_mai_car, 0);
    lv_img_set_offset_x(ui_mai_car, 0);
    lv_img_set_offset_y(ui_mai_car, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_mai_car, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_mai_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_mai_car, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_mai_car, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_mai_car, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_mai_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_mai_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_mai_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_mai_car, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_mai_car, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_mai_car, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_mai_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_mai_car, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_mai_car, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_mai_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_mai_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_mai_car, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_mai_car, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_mai_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_mai_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_mai_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_mai_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_mai_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_mai_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_mai_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_mai_car, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_mai_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_mai_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_mai_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_image_18 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: image_18 */
    ui_image_18 = lv_img_create(parent);
    lv_obj_set_pos(ui_image_18, 398, 201);
    lv_obj_set_size(ui_image_18, 3, 97);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_image_18, "/RES/img_ui_43_3x97.ezip");
    lv_img_set_zoom(ui_image_18, 256);
    lv_img_set_pivot(ui_image_18, 1, 48);
    lv_img_set_angle(ui_image_18, 0);
    lv_img_set_offset_x(ui_image_18, 0);
    lv_img_set_offset_y(ui_image_18, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_image_18, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_image_18, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_image_18, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_image_18, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_image_18, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_image_18, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_image_18, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_image_18, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_image_18, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_image_18, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_image_18, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_image_18, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_image_18, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_image_18, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_image_18, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_image_18, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_image_18, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_image_18, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_image_18, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_image_18, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_image_18, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_image_18, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_image_18, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_image_18, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_image_18, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_image_18, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_image_18, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_image_18, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_image_18, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_left_pepol ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: left_pepol */
    ui_left_pepol = lv_img_create(parent);
    lv_obj_set_pos(ui_left_pepol, 241, 225);
    lv_obj_set_size(ui_left_pepol, 27, 45);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_left_pepol, "/RES/img_ui_36_27x45.ezip");
    lv_img_set_zoom(ui_left_pepol, 256);
    lv_img_set_pivot(ui_left_pepol, 13, 22);
    lv_img_set_angle(ui_left_pepol, 0);
    lv_img_set_offset_x(ui_left_pepol, 0);
    lv_img_set_offset_y(ui_left_pepol, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_left_pepol, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_left_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_left_pepol, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_left_pepol, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_left_pepol, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_left_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_left_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_left_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_left_pepol, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_left_pepol, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_left_pepol, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_left_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_left_pepol, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_left_pepol, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_left_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_left_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_left_pepol, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_left_pepol, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_left_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_left_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_left_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_left_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_left_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_left_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_left_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_left_pepol, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_left_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_left_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_left_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_right_pepol ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: right_pepol */
    ui_right_pepol = lv_img_create(parent);
    lv_obj_set_pos(ui_right_pepol, 599, 351);
    lv_obj_set_size(ui_right_pepol, 27, 45);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_right_pepol, "/RES/img_ui_23_27x45.ezip");
    lv_img_set_zoom(ui_right_pepol, 256);
    lv_img_set_pivot(ui_right_pepol, 13, 22);
    lv_img_set_angle(ui_right_pepol, 0);
    lv_img_set_offset_x(ui_right_pepol, 0);
    lv_img_set_offset_y(ui_right_pepol, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_right_pepol, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_right_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_right_pepol, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_right_pepol, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_right_pepol, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_right_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_right_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_right_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_right_pepol, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_right_pepol, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_right_pepol, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_right_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_right_pepol, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_right_pepol, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_right_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_right_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_right_pepol, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_right_pepol, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_right_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_right_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_right_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_right_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_right_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_right_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_right_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_right_pepol, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_right_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_right_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_right_pepol, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_container_8 ===== */
    /* ---- 基础属性 ---- */
    /* 创建对象: container_8 */
    ui_container_8 = lv_obj_create(parent);
    lv_obj_set_pos(ui_container_8, 0, 4);
    lv_obj_set_size(ui_container_8, 800, 63);
    lv_obj_set_scrollbar_mode(ui_container_8, LV_SCROLLBAR_MODE_OFF);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_container_8, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_container_8, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_container_8, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_container_8, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_container_8, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_container_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_container_8, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_container_8, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_container_8, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_container_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_container_8, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_container_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_container_8, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_container_8, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_container_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_container_8, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_container_8, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_container_8, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_container_8, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_container_8, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_container_8, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_container_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_container_8, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_container_8, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_container_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_container_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_container_8, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_two_point_left_led ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: two_point_left_led */
    ui_two_point_left_led = lv_img_create(ui_container_8);
    lv_obj_set_pos(ui_two_point_left_led, 2, -3);
    lv_obj_set_size(ui_two_point_left_led, 25, 25);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_two_point_left_led, "/RES/img_ui_53_25x25.ezip");
    lv_img_set_zoom(ui_two_point_left_led, 256);
    lv_img_set_pivot(ui_two_point_left_led, 12, 12);
    lv_img_set_angle(ui_two_point_left_led, 0);
    lv_img_set_offset_x(ui_two_point_left_led, 0);
    lv_img_set_offset_y(ui_two_point_left_led, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_two_point_left_led, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_two_point_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_two_point_left_led, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_two_point_left_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_two_point_left_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_two_point_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_two_point_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_two_point_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_two_point_left_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_two_point_left_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_two_point_left_led, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_two_point_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_two_point_left_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_two_point_left_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_two_point_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_two_point_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_two_point_left_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_two_point_left_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_two_point_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_two_point_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_two_point_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_two_point_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_two_point_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_two_point_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_two_point_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_two_point_left_led, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_two_point_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_two_point_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_two_point_left_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_two_point_right_led ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: two_point_right_led */
    ui_two_point_right_led = lv_img_create(ui_container_8);
    lv_obj_set_pos(ui_two_point_right_led, 728, -3);
    lv_obj_set_size(ui_two_point_right_led, 25, 25);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_two_point_right_led, "/RES/img_ui_24_25x25.ezip");
    lv_img_set_zoom(ui_two_point_right_led, 256);
    lv_img_set_pivot(ui_two_point_right_led, 12, 12);
    lv_img_set_angle(ui_two_point_right_led, 0);
    lv_img_set_offset_x(ui_two_point_right_led, 0);
    lv_img_set_offset_y(ui_two_point_right_led, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_two_point_right_led, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_two_point_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_two_point_right_led, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_two_point_right_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_two_point_right_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_two_point_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_two_point_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_two_point_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_two_point_right_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_two_point_right_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_two_point_right_led, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_two_point_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_two_point_right_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_two_point_right_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_two_point_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_two_point_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_two_point_right_led, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_two_point_right_led, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_two_point_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_two_point_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_two_point_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_two_point_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_two_point_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_two_point_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_two_point_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_two_point_right_led, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_two_point_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_two_point_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_two_point_right_led, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_image_20 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: image_20 */
    ui_image_20 = lv_img_create(ui_container_8);
    lv_obj_set_pos(ui_image_20, 58, -2);
    lv_obj_set_size(ui_image_20, 25, 25);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_image_20, "/RES/img_ui_13_25x25.ezip");
    lv_img_set_zoom(ui_image_20, 256);
    lv_img_set_pivot(ui_image_20, 12, 12);
    lv_img_set_angle(ui_image_20, 0);
    lv_img_set_offset_x(ui_image_20, 0);
    lv_img_set_offset_y(ui_image_20, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_image_20, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_image_20, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_image_20, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_image_20, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_image_20, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_image_20, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_image_20, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_image_20, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_image_20, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_image_20, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_image_20, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_image_20, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_image_20, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_image_20, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_image_20, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_image_20, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_image_20, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_image_20, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_image_20, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_image_20, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_image_20, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_image_20, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_image_20, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_image_20, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_image_20, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_image_20, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_image_20, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_image_20, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_image_20, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_image_21 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: image_21 */
    ui_image_21 = lv_img_create(ui_container_8);
    lv_obj_set_pos(ui_image_21, 665, -4);
    lv_obj_set_size(ui_image_21, 37, 27);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_image_21, "/RES/img_ui_15_37x27.ezip");
    lv_img_set_zoom(ui_image_21, 256);
    lv_img_set_pivot(ui_image_21, 18, 13);
    lv_img_set_angle(ui_image_21, 0);
    lv_img_set_offset_x(ui_image_21, 0);
    lv_img_set_offset_y(ui_image_21, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_image_21, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_image_21, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_image_21, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_image_21, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_image_21, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_image_21, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_image_21, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_image_21, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_image_21, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_image_21, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_image_21, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_image_21, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_image_21, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_image_21, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_image_21, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_image_21, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_image_21, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_image_21, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_image_21, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_image_21, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_image_21, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_image_21, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_image_21, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_image_21, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_image_21, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_image_21, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_image_21, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_image_21, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_image_21, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_two_point_set_seting ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: two_point_set_seting */
    ui_two_point_set_seting = lv_img_create(ui_container_8);
    lv_obj_set_pos(ui_two_point_set_seting, 151, -7);
    lv_obj_set_size(ui_two_point_set_seting, 33, 34);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_two_point_set_seting, "/RES/img_ui_30_33x34.ezip");
    lv_img_set_zoom(ui_two_point_set_seting, 256);
    lv_img_set_pivot(ui_two_point_set_seting, 16, 17);
    lv_img_set_angle(ui_two_point_set_seting, 0);
    lv_img_set_offset_x(ui_two_point_set_seting, 0);
    lv_img_set_offset_y(ui_two_point_set_seting, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_two_point_set_seting, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_two_point_set_seting, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_two_point_set_seting, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_two_point_set_seting, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_two_point_set_seting, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_two_point_set_seting, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_two_point_set_seting, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_two_point_set_seting, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_two_point_set_seting, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_two_point_set_seting, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_two_point_set_seting, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_two_point_set_seting, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_two_point_set_seting, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_two_point_set_seting, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_two_point_set_seting, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_two_point_set_seting, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_two_point_set_seting, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_two_point_set_seting, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_two_point_set_seting, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_two_point_set_seting, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_two_point_set_seting, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_two_point_set_seting, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_two_point_set_seting, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_two_point_set_seting, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_two_point_set_seting, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_two_point_set_seting, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_two_point_set_seting, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_two_point_set_seting, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_two_point_set_seting, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_image_23 ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: image_23 */
    ui_image_23 = lv_img_create(ui_container_8);
    lv_obj_set_pos(ui_image_23, 206, -7);
    lv_obj_set_size(ui_image_23, 33, 34);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_image_23, "/RES/img_ui_47_33x34.ezip");
    lv_img_set_zoom(ui_image_23, 256);
    lv_img_set_pivot(ui_image_23, 16, 17);
    lv_img_set_angle(ui_image_23, 0);
    lv_img_set_offset_x(ui_image_23, 0);
    lv_img_set_offset_y(ui_image_23, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_image_23, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_image_23, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_image_23, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_image_23, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_image_23, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_image_23, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_image_23, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_image_23, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_image_23, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_image_23, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_image_23, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_image_23, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_image_23, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_image_23, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_image_23, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_image_23, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_image_23, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_image_23, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_image_23, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_image_23, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_image_23, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_image_23, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_image_23, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_image_23, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_image_23, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_image_23, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_image_23, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_image_23, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_image_23, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_two_point_set_nv ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: two_point_set_nv */
    ui_two_point_set_nv = lv_img_create(ui_container_8);
    lv_obj_set_pos(ui_two_point_set_nv, 490, -7);
    lv_obj_set_size(ui_two_point_set_nv, 33, 34);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_two_point_set_nv, "/RES/img_ui_21_33x34.ezip");
    lv_img_set_zoom(ui_two_point_set_nv, 256);
    lv_img_set_pivot(ui_two_point_set_nv, 16, 17);
    lv_img_set_angle(ui_two_point_set_nv, 0);
    lv_img_set_offset_x(ui_two_point_set_nv, 0);
    lv_img_set_offset_y(ui_two_point_set_nv, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_two_point_set_nv, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_two_point_set_nv, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_two_point_set_nv, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_two_point_set_nv, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_two_point_set_nv, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_two_point_set_nv, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_two_point_set_nv, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_two_point_set_nv, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_two_point_set_nv, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_two_point_set_nv, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_two_point_set_nv, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_two_point_set_nv, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_two_point_set_nv, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_two_point_set_nv, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_two_point_set_nv, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_two_point_set_nv, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_two_point_set_nv, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_two_point_set_nv, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_two_point_set_nv, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_two_point_set_nv, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_two_point_set_nv, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_two_point_set_nv, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_two_point_set_nv, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_two_point_set_nv, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_two_point_set_nv, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_two_point_set_nv, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_two_point_set_nv, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_two_point_set_nv, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_two_point_set_nv, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_two_point_set_car ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: two_point_set_car */
    ui_two_point_set_car = lv_img_create(ui_container_8);
    lv_obj_set_pos(ui_two_point_set_car, 536, -7);
    lv_obj_set_size(ui_two_point_set_car, 33, 34);
    /* ---- 核心属性 ---- */
    lv_img_set_src(ui_two_point_set_car, "/RES/img_ui_1_33x34.ezip");
    lv_img_set_zoom(ui_two_point_set_car, 256);
    lv_img_set_pivot(ui_two_point_set_car, 16, 17);
    lv_img_set_angle(ui_two_point_set_car, 0);
    lv_img_set_offset_x(ui_two_point_set_car, 0);
    lv_img_set_offset_y(ui_two_point_set_car, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_two_point_set_car, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_two_point_set_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_two_point_set_car, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_two_point_set_car, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_two_point_set_car, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_two_point_set_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_two_point_set_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_two_point_set_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_two_point_set_car, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_two_point_set_car, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_two_point_set_car, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_two_point_set_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_two_point_set_car, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_two_point_set_car, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_two_point_set_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_two_point_set_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_two_point_set_car, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_two_point_set_car, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_two_point_set_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_two_point_set_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_two_point_set_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_two_point_set_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_two_point_set_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_two_point_set_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_two_point_set_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_two_point_set_car, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_two_point_set_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_two_point_set_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_two_point_set_car, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_two_point_time_text ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: two_point_time_text */
    ui_two_point_time_text = lv_label_create(ui_container_8);
    lv_obj_set_pos(ui_two_point_time_text, 336, -22);
    lv_obj_set_size(ui_two_point_time_text, 83, 39);
    lv_label_set_text(ui_two_point_time_text, "12:20");
    lv_label_set_long_mode(ui_two_point_time_text, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_two_point_time_text, 0);
    lv_label_set_text_sel_end(ui_two_point_time_text, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_two_point_time_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_two_point_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_two_point_time_text, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_two_point_time_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_two_point_time_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_two_point_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_two_point_time_text, lv_color_hex(0xF5F5F5), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_two_point_time_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_two_point_time_text, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_two_point_time_text, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_two_point_time_text, font_montserratMedium_32, "montserratMedium", 32);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_two_point_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_two_point_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_two_point_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_two_point_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_two_point_time_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_two_point_time_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_two_point_time_text, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_two_point_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_two_point_time_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_two_point_time_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_two_point_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_two_point_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_two_point_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_two_point_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_two_point_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_two_point_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_two_point_time_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_two_point_time_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_two_point_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_two_point_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_two_point_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_two_point_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_two_point_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_two_point_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_two_point_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_two_point_time_text, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_two_point_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_two_point_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_two_point_time_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_label_9 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: label_9 */
    ui_label_9 = lv_label_create(parent);
    lv_obj_set_pos(ui_label_9, 84, 190);
    lv_obj_set_size(ui_label_9, 58, 40);
    lv_label_set_text(ui_label_9, "199\n");
    lv_label_set_long_mode(ui_label_9, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_label_9, 0);
    lv_label_set_text_sel_end(ui_label_9, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_label_9, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_label_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_label_9, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_label_9, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_label_9, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_label_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_label_9, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_label_9, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_label_9, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_label_9, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_label_9, font_montserratMedium_32, "montserratMedium", 32);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_label_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_label_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_label_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_label_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_label_9, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_label_9, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_label_9, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_label_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_label_9, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_label_9, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_label_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_label_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_label_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_label_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_label_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_label_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_label_9, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_label_9, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_label_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_label_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_label_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_label_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_label_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_label_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_label_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_label_9, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_label_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_label_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_label_9, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_label_9_copy1 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: label_9_copy1 */
    ui_label_9_copy1 = lv_label_create(parent);
    lv_obj_set_pos(ui_label_9_copy1, 658, 189);
    lv_obj_set_size(ui_label_9_copy1, 58, 40);
    lv_label_set_text(ui_label_9_copy1, "199\n");
    lv_label_set_long_mode(ui_label_9_copy1, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_label_9_copy1, 0);
    lv_label_set_text_sel_end(ui_label_9_copy1, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_label_9_copy1, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_label_9_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_label_9_copy1, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_label_9_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_label_9_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_label_9_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_label_9_copy1, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_label_9_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_label_9_copy1, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_label_9_copy1, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_label_9_copy1, font_montserratMedium_32, "montserratMedium", 32);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_label_9_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_label_9_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_label_9_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_label_9_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_label_9_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_label_9_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_label_9_copy1, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_label_9_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_label_9_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_label_9_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_label_9_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_label_9_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_label_9_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_label_9_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_label_9_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_label_9_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_label_9_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_label_9_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_label_9_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_label_9_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_label_9_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_label_9_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_label_9_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_label_9_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_label_9_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_label_9_copy1, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_label_9_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_label_9_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_label_9_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_label_10 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: label_10 */
    ui_label_10 = lv_label_create(parent);
    lv_obj_set_pos(ui_label_10, 286, 80);
    lv_obj_set_size(ui_label_10, 229, 117);
    lv_label_set_text(ui_label_10, "199\n");
    lv_label_set_long_mode(ui_label_10, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_label_10, 0);
    lv_label_set_text_sel_end(ui_label_10, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_label_10, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_label_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_label_10, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_label_10, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_label_10, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_label_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_label_10, lv_color_hex(0xF5F5F5), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_label_10, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_label_10, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_label_10, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_label_10, font_HuaWenHuPo_128, "HuaWenHuPo", 128);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_label_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_label_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_label_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_label_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_label_10, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_label_10, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_label_10, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_label_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_label_10, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_label_10, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_label_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_label_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_label_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_label_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_label_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_label_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_label_10, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_label_10, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_label_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_label_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_label_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_label_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_label_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_label_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_label_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_label_10, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_label_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_label_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_label_10, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_label_8_copy1 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: label_8_copy1 */
    ui_label_8_copy1 = app_ui_optimize_txtimg_create(parent);
    lv_obj_set_pos(ui_label_8_copy1, 378, 187);
    lv_obj_set_size(ui_label_8_copy1, 46, 27);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_label_8_copy1, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_label_8_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_label_8_copy1, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_label_8_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_label_8_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_label_8_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_label_8_copy1, lv_color_hex(0xF5F5F5), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_label_8_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_label_8_copy1, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_label_8_copy1, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_label_8_copy1, font_montserratMedium_24, "montserratMedium", 24);
    app_ui_optimize_txtimg_set_text(ui_label_8_copy1, "km");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_label_8_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_label_8_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_label_8_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_label_8_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_label_8_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_label_8_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_label_8_copy1, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_label_8_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_label_8_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_label_8_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_label_8_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_label_8_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_label_8_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_label_8_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_label_8_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_label_8_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_label_8_copy1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_label_8_copy1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_label_8_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_label_8_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_label_8_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_label_8_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_label_8_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_label_8_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_label_8_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_label_8_copy1, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_label_8_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_label_8_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_label_8_copy1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_trap_a ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: trap_a */
    ui_trap_a = app_ui_optimize_txtimg_create(parent);
    lv_obj_set_pos(ui_trap_a, 7, 442);
    lv_obj_set_size(ui_trap_a, 99, 26);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_trap_a, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_trap_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_trap_a, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_trap_a, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_trap_a, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_trap_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_trap_a, lv_color_hex(0xF5F5F5), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_trap_a, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_trap_a, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_trap_a, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_trap_a, font_montserratMedium_24, "montserratMedium", 24);
    app_ui_optimize_txtimg_set_text(ui_trap_a, "TRAP A:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_trap_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_trap_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_trap_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_trap_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_trap_a, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_trap_a, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_trap_a, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_trap_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_trap_a, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_trap_a, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_trap_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_trap_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_trap_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_trap_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_trap_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_trap_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_trap_a, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_trap_a, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_trap_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_trap_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_trap_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_trap_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_trap_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_trap_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_trap_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_trap_a, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_trap_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_trap_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_trap_a, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_trap_a_text ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: trap_a_text */
    ui_trap_a_text = lv_label_create(parent);
    lv_obj_set_pos(ui_trap_a_text, 113, 442);
    lv_obj_set_size(ui_trap_a_text, 61, 26);
    lv_label_set_text(ui_trap_a_text, "9999");
    lv_label_set_long_mode(ui_trap_a_text, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_trap_a_text, 0);
    lv_label_set_text_sel_end(ui_trap_a_text, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_trap_a_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_trap_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_trap_a_text, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_trap_a_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_trap_a_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_trap_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_trap_a_text, lv_color_hex(0xF5F5F5), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_trap_a_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_trap_a_text, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_trap_a_text, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_trap_a_text, font_montserratMedium_24, "montserratMedium", 24);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_trap_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_trap_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_trap_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_trap_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_trap_a_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_trap_a_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_trap_a_text, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_trap_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_trap_a_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_trap_a_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_trap_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_trap_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_trap_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_trap_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_trap_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_trap_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_trap_a_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_trap_a_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_trap_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_trap_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_trap_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_trap_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_trap_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_trap_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_trap_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_trap_a_text, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_trap_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_trap_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_trap_a_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_trap_a_uint ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: trap_a_uint */
    ui_trap_a_uint = app_ui_optimize_txtimg_create(parent);
    lv_obj_set_pos(ui_trap_a_uint, 174, 442);
    lv_obj_set_size(ui_trap_a_uint, 47, 26);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_trap_a_uint, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_trap_a_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_trap_a_uint, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_trap_a_uint, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_trap_a_uint, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_trap_a_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_trap_a_uint, lv_color_hex(0xF5F5F5), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_trap_a_uint, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_trap_a_uint, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_trap_a_uint, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_trap_a_uint, font_montserratMedium_24, "montserratMedium", 24);
    app_ui_optimize_txtimg_set_text(ui_trap_a_uint, "km");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_trap_a_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_trap_a_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_trap_a_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_trap_a_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_trap_a_uint, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_trap_a_uint, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_trap_a_uint, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_trap_a_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_trap_a_uint, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_trap_a_uint, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_trap_a_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_trap_a_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_trap_a_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_trap_a_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_trap_a_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_trap_a_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_trap_a_uint, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_trap_a_uint, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_trap_a_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_trap_a_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_trap_a_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_trap_a_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_trap_a_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_trap_a_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_trap_a_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_trap_a_uint, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_trap_a_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_trap_a_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_trap_a_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_odo ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: odo */
    ui_odo = app_ui_optimize_txtimg_create(parent);
    lv_obj_set_pos(ui_odo, 305, 444);
    lv_obj_set_size(ui_odo, 74, 26);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_odo, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_odo, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_odo, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_odo, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_odo, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_odo, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_odo, lv_color_hex(0xF5F5F5), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_odo, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_odo, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_odo, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_odo, font_montserratMedium_24, "montserratMedium", 24);
    app_ui_optimize_txtimg_set_text(ui_odo, "ODO:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_odo, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_odo, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_odo, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_odo, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_odo, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_odo, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_odo, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_odo, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_odo, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_odo, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_odo, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_odo, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_odo, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_odo, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_odo, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_odo, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_odo, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_odo, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_odo, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_odo, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_odo, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_odo, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_odo, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_odo, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_odo, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_odo, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_odo, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_odo, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_odo, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_odo_text ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: odo_text */
    ui_odo_text = lv_label_create(parent);
    lv_obj_set_pos(ui_odo_text, 387, 444);
    lv_obj_set_size(ui_odo_text, 61, 26);
    lv_label_set_text(ui_odo_text, "9999");
    lv_label_set_long_mode(ui_odo_text, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_odo_text, 0);
    lv_label_set_text_sel_end(ui_odo_text, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_odo_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_odo_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_odo_text, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_odo_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_odo_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_odo_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_odo_text, lv_color_hex(0xF5F5F5), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_odo_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_odo_text, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_odo_text, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_odo_text, font_montserratMedium_24, "montserratMedium", 24);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_odo_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_odo_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_odo_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_odo_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_odo_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_odo_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_odo_text, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_odo_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_odo_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_odo_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_odo_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_odo_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_odo_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_odo_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_odo_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_odo_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_odo_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_odo_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_odo_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_odo_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_odo_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_odo_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_odo_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_odo_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_odo_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_odo_text, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_odo_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_odo_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_odo_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_odo_uint ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: odo_uint */
    ui_odo_uint = app_ui_optimize_txtimg_create(parent);
    lv_obj_set_pos(ui_odo_uint, 448, 444);
    lv_obj_set_size(ui_odo_uint, 47, 26);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_odo_uint, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_odo_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_odo_uint, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_odo_uint, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_odo_uint, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_odo_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_odo_uint, lv_color_hex(0xF5F5F5), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_odo_uint, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_odo_uint, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_odo_uint, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_odo_uint, font_montserratMedium_24, "montserratMedium", 24);
    app_ui_optimize_txtimg_set_text(ui_odo_uint, "km");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_odo_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_odo_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_odo_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_odo_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_odo_uint, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_odo_uint, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_odo_uint, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_odo_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_odo_uint, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_odo_uint, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_odo_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_odo_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_odo_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_odo_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_odo_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_odo_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_odo_uint, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_odo_uint, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_odo_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_odo_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_odo_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_odo_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_odo_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_odo_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_odo_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_odo_uint, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_odo_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_odo_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_odo_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_trap_b ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: trap_b */
    ui_trap_b = app_ui_optimize_txtimg_create(parent);
    lv_obj_set_pos(ui_trap_b, 586, 444);
    lv_obj_set_size(ui_trap_b, 99, 26);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_trap_b, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_trap_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_trap_b, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_trap_b, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_trap_b, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_trap_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_trap_b, lv_color_hex(0xF5F5F5), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_trap_b, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_trap_b, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_trap_b, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_trap_b, font_montserratMedium_24, "montserratMedium", 24);
    app_ui_optimize_txtimg_set_text(ui_trap_b, "TRAP B:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_trap_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_trap_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_trap_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_trap_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_trap_b, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_trap_b, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_trap_b, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_trap_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_trap_b, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_trap_b, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_trap_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_trap_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_trap_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_trap_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_trap_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_trap_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_trap_b, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_trap_b, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_trap_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_trap_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_trap_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_trap_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_trap_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_trap_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_trap_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_trap_b, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_trap_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_trap_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_trap_b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_trap_b_text ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: trap_b_text */
    ui_trap_b_text = lv_label_create(parent);
    lv_obj_set_pos(ui_trap_b_text, 692, 444);
    lv_obj_set_size(ui_trap_b_text, 61, 26);
    lv_label_set_text(ui_trap_b_text, "9999");
    lv_label_set_long_mode(ui_trap_b_text, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_trap_b_text, 0);
    lv_label_set_text_sel_end(ui_trap_b_text, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_trap_b_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_trap_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_trap_b_text, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_trap_b_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_trap_b_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_trap_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_trap_b_text, lv_color_hex(0xF5F5F5), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_trap_b_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_trap_b_text, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_trap_b_text, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_trap_b_text, font_montserratMedium_24, "montserratMedium", 24);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_trap_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_trap_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_trap_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_trap_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_trap_b_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_trap_b_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_trap_b_text, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_trap_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_trap_b_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_trap_b_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_trap_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_trap_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_trap_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_trap_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_trap_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_trap_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_trap_b_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_trap_b_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_trap_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_trap_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_trap_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_trap_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_trap_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_trap_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_trap_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_trap_b_text, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_trap_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_trap_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_trap_b_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_trap_b_uint ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: trap_b_uint */
    ui_trap_b_uint = app_ui_optimize_txtimg_create(parent);
    lv_obj_set_pos(ui_trap_b_uint, 753, 444);
    lv_obj_set_size(ui_trap_b_uint, 47, 26);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_trap_b_uint, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_trap_b_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_trap_b_uint, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_trap_b_uint, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_trap_b_uint, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_trap_b_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_trap_b_uint, lv_color_hex(0xF5F5F5), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_trap_b_uint, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_trap_b_uint, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_trap_b_uint, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_trap_b_uint, font_montserratMedium_24, "montserratMedium", 24);
    app_ui_optimize_txtimg_set_text(ui_trap_b_uint, "km");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_trap_b_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_trap_b_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_trap_b_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_trap_b_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_trap_b_uint, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_trap_b_uint, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_trap_b_uint, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_trap_b_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_trap_b_uint, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_trap_b_uint, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_trap_b_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_trap_b_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_trap_b_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_trap_b_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_trap_b_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_trap_b_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_trap_b_uint, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_trap_b_uint, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_trap_b_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_trap_b_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_trap_b_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_trap_b_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_trap_b_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_trap_b_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_trap_b_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_trap_b_uint, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_trap_b_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_trap_b_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_trap_b_uint, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_scan_ctr ===== */
    /* ---- 基础属性 ---- */
    /* 创建对象: scan_ctr */
    ui_scan_ctr = lv_obj_create(parent);
    lv_obj_set_pos(ui_scan_ctr, 227, 73);
    lv_obj_set_size(ui_scan_ctr, 345, 340);
    lv_obj_add_flag(ui_scan_ctr, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_scrollbar_mode(ui_scan_ctr, LV_SCROLLBAR_MODE_OFF);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_scan_ctr, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_scan_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_scan_ctr, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_scan_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_scan_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_scan_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_scan_ctr, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_scan_ctr, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_scan_ctr, lv_color_hex(0xE0E0E0), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_scan_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_scan_ctr, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_scan_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_scan_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_scan_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_scan_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_scan_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_scan_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_scan_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_scan_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_scan_ctr, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_scan_ctr, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_scan_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_scan_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_scan_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_scan_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_scan_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_scan_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_scan_dev_1 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: scan_dev_1 */
    ui_scan_dev_1 = app_ui_optimize_txtimg_create(ui_scan_ctr);
    lv_obj_set_pos(ui_scan_dev_1, 5, 45);
    lv_obj_set_size(ui_scan_dev_1, 50, 36);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_scan_dev_1, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_scan_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_scan_dev_1, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_scan_dev_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_scan_dev_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_scan_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_scan_dev_1, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_scan_dev_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_scan_dev_1, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_scan_dev_1, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_scan_dev_1, font_montserratMedium_24, "montserratMedium", 24);
lv_obj_set_style_text_color(ui_scan_dev_1, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_scan_dev_1, "dev:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_scan_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_scan_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_scan_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_scan_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_scan_dev_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_scan_dev_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_scan_dev_1, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_scan_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_scan_dev_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_scan_dev_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_scan_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_scan_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_scan_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_scan_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_scan_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_scan_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_scan_dev_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_scan_dev_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_scan_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_scan_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_scan_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_scan_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_scan_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_scan_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_scan_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_scan_dev_1, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_scan_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_scan_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_scan_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_scan_dev_2 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: scan_dev_2 */
    ui_scan_dev_2 = app_ui_optimize_txtimg_create(ui_scan_ctr);
    lv_obj_set_pos(ui_scan_dev_2, 5, 88);
    lv_obj_set_size(ui_scan_dev_2, 50, 36);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_scan_dev_2, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_scan_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_scan_dev_2, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_scan_dev_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_scan_dev_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_scan_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_scan_dev_2, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_scan_dev_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_scan_dev_2, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_scan_dev_2, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_scan_dev_2, font_montserratMedium_24, "montserratMedium", 24);
lv_obj_set_style_text_color(ui_scan_dev_2, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_scan_dev_2, "dev:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_scan_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_scan_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_scan_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_scan_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_scan_dev_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_scan_dev_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_scan_dev_2, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_scan_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_scan_dev_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_scan_dev_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_scan_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_scan_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_scan_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_scan_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_scan_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_scan_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_scan_dev_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_scan_dev_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_scan_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_scan_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_scan_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_scan_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_scan_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_scan_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_scan_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_scan_dev_2, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_scan_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_scan_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_scan_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_scan_dev_3 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: scan_dev_3 */
    ui_scan_dev_3 = app_ui_optimize_txtimg_create(ui_scan_ctr);
    lv_obj_set_pos(ui_scan_dev_3, 5, 131);
    lv_obj_set_size(ui_scan_dev_3, 50, 36);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_scan_dev_3, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_scan_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_scan_dev_3, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_scan_dev_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_scan_dev_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_scan_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_scan_dev_3, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_scan_dev_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_scan_dev_3, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_scan_dev_3, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_scan_dev_3, font_montserratMedium_24, "montserratMedium", 24);
lv_obj_set_style_text_color(ui_scan_dev_3, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_scan_dev_3, "dev:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_scan_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_scan_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_scan_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_scan_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_scan_dev_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_scan_dev_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_scan_dev_3, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_scan_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_scan_dev_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_scan_dev_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_scan_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_scan_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_scan_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_scan_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_scan_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_scan_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_scan_dev_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_scan_dev_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_scan_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_scan_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_scan_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_scan_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_scan_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_scan_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_scan_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_scan_dev_3, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_scan_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_scan_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_scan_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_scan_dev_4 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: scan_dev_4 */
    ui_scan_dev_4 = app_ui_optimize_txtimg_create(ui_scan_ctr);
    lv_obj_set_pos(ui_scan_dev_4, 5, 174);
    lv_obj_set_size(ui_scan_dev_4, 50, 36);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_scan_dev_4, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_scan_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_scan_dev_4, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_scan_dev_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_scan_dev_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_scan_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_scan_dev_4, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_scan_dev_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_scan_dev_4, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_scan_dev_4, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_scan_dev_4, font_montserratMedium_24, "montserratMedium", 24);
lv_obj_set_style_text_color(ui_scan_dev_4, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_scan_dev_4, "dev:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_scan_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_scan_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_scan_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_scan_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_scan_dev_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_scan_dev_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_scan_dev_4, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_scan_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_scan_dev_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_scan_dev_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_scan_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_scan_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_scan_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_scan_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_scan_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_scan_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_scan_dev_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_scan_dev_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_scan_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_scan_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_scan_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_scan_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_scan_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_scan_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_scan_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_scan_dev_4, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_scan_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_scan_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_scan_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_scan_dev_5 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: scan_dev_5 */
    ui_scan_dev_5 = app_ui_optimize_txtimg_create(ui_scan_ctr);
    lv_obj_set_pos(ui_scan_dev_5, 5, 217);
    lv_obj_set_size(ui_scan_dev_5, 50, 36);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_scan_dev_5, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_scan_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_scan_dev_5, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_scan_dev_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_scan_dev_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_scan_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_scan_dev_5, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_scan_dev_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_scan_dev_5, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_scan_dev_5, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_scan_dev_5, font_montserratMedium_24, "montserratMedium", 24);
lv_obj_set_style_text_color(ui_scan_dev_5, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_scan_dev_5, "dev:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_scan_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_scan_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_scan_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_scan_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_scan_dev_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_scan_dev_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_scan_dev_5, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_scan_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_scan_dev_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_scan_dev_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_scan_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_scan_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_scan_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_scan_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_scan_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_scan_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_scan_dev_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_scan_dev_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_scan_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_scan_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_scan_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_scan_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_scan_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_scan_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_scan_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_scan_dev_5, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_scan_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_scan_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_scan_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_scan_dev_tile ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: scan_dev_tile */
    ui_scan_dev_tile = app_ui_optimize_txtimg_create(ui_scan_ctr);
    lv_obj_set_pos(ui_scan_dev_tile, 82, 5);
    lv_obj_set_size(ui_scan_dev_tile, 180, 32);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_scan_dev_tile, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_scan_dev_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_scan_dev_tile, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_scan_dev_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_scan_dev_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_scan_dev_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_scan_dev_tile, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_scan_dev_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_scan_dev_tile, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_scan_dev_tile, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_scan_dev_tile, font_HuaWenHuPo_24, "HuaWenHuPo", 24);
lv_obj_set_style_text_color(ui_scan_dev_tile, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_scan_dev_tile, "扫描结果");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_scan_dev_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_scan_dev_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_scan_dev_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_scan_dev_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_scan_dev_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_scan_dev_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_scan_dev_tile, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_scan_dev_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_scan_dev_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_scan_dev_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_scan_dev_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_scan_dev_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_scan_dev_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_scan_dev_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_scan_dev_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_scan_dev_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_scan_dev_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_scan_dev_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_scan_dev_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_scan_dev_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_scan_dev_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_scan_dev_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_scan_dev_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_scan_dev_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_scan_dev_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_scan_dev_tile, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_scan_dev_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_scan_dev_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_scan_dev_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_scan_name_1 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: scan_name_1 */
    ui_scan_name_1 = lv_label_create(ui_scan_ctr);
    lv_obj_set_pos(ui_scan_name_1, 58, 45);
    lv_obj_set_size(ui_scan_name_1, 250, 36);
    lv_label_set_text(ui_scan_name_1, "设备123abc");
    lv_label_set_long_mode(ui_scan_name_1, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_scan_name_1, 0);
    lv_label_set_text_sel_end(ui_scan_name_1, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_scan_name_1, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_scan_name_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_scan_name_1, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_scan_name_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_scan_name_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_scan_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_scan_name_1, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_scan_name_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_scan_name_1, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_scan_name_1, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_scan_name_1, font_ARIALUNI_24, "ARIALUNI", 24);
lv_obj_set_style_text_color(ui_scan_name_1, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_scan_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_scan_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_scan_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_scan_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_scan_name_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_scan_name_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_scan_name_1, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_scan_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_scan_name_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_scan_name_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_scan_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_scan_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_scan_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_scan_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_scan_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_scan_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_scan_name_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_scan_name_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_scan_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_scan_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_scan_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_scan_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_scan_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_scan_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_scan_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_scan_name_1, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_scan_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_scan_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_scan_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_scan_name_2 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: scan_name_2 */
    ui_scan_name_2 = lv_label_create(ui_scan_ctr);
    lv_obj_set_pos(ui_scan_name_2, 58, 88);
    lv_obj_set_size(ui_scan_name_2, 250, 36);
    lv_label_set_text(ui_scan_name_2, "设备123abc");
    lv_label_set_long_mode(ui_scan_name_2, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_scan_name_2, 0);
    lv_label_set_text_sel_end(ui_scan_name_2, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_scan_name_2, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_scan_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_scan_name_2, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_scan_name_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_scan_name_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_scan_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_scan_name_2, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_scan_name_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_scan_name_2, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_scan_name_2, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_scan_name_2, font_ARIALUNI_24, "ARIALUNI", 24);
lv_obj_set_style_text_color(ui_scan_name_2, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_scan_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_scan_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_scan_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_scan_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_scan_name_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_scan_name_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_scan_name_2, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_scan_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_scan_name_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_scan_name_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_scan_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_scan_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_scan_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_scan_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_scan_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_scan_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_scan_name_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_scan_name_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_scan_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_scan_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_scan_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_scan_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_scan_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_scan_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_scan_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_scan_name_2, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_scan_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_scan_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_scan_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_scan_name_3 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: scan_name_3 */
    ui_scan_name_3 = lv_label_create(ui_scan_ctr);
    lv_obj_set_pos(ui_scan_name_3, 58, 131);
    lv_obj_set_size(ui_scan_name_3, 250, 36);
    lv_label_set_text(ui_scan_name_3, "设备123abc");
    lv_label_set_long_mode(ui_scan_name_3, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_scan_name_3, 0);
    lv_label_set_text_sel_end(ui_scan_name_3, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_scan_name_3, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_scan_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_scan_name_3, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_scan_name_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_scan_name_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_scan_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_scan_name_3, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_scan_name_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_scan_name_3, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_scan_name_3, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_scan_name_3, font_ARIALUNI_24, "ARIALUNI", 24);
lv_obj_set_style_text_color(ui_scan_name_3, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_scan_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_scan_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_scan_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_scan_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_scan_name_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_scan_name_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_scan_name_3, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_scan_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_scan_name_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_scan_name_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_scan_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_scan_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_scan_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_scan_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_scan_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_scan_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_scan_name_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_scan_name_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_scan_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_scan_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_scan_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_scan_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_scan_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_scan_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_scan_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_scan_name_3, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_scan_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_scan_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_scan_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_scan_name_4 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: scan_name_4 */
    ui_scan_name_4 = lv_label_create(ui_scan_ctr);
    lv_obj_set_pos(ui_scan_name_4, 58, 174);
    lv_obj_set_size(ui_scan_name_4, 250, 36);
    lv_label_set_text(ui_scan_name_4, "设备123abc");
    lv_label_set_long_mode(ui_scan_name_4, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_scan_name_4, 0);
    lv_label_set_text_sel_end(ui_scan_name_4, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_scan_name_4, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_scan_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_scan_name_4, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_scan_name_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_scan_name_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_scan_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_scan_name_4, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_scan_name_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_scan_name_4, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_scan_name_4, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_scan_name_4, font_ARIALUNI_24, "ARIALUNI", 24);
lv_obj_set_style_text_color(ui_scan_name_4, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_scan_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_scan_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_scan_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_scan_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_scan_name_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_scan_name_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_scan_name_4, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_scan_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_scan_name_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_scan_name_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_scan_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_scan_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_scan_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_scan_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_scan_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_scan_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_scan_name_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_scan_name_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_scan_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_scan_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_scan_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_scan_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_scan_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_scan_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_scan_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_scan_name_4, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_scan_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_scan_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_scan_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_scan_name_5 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: scan_name_5 */
    ui_scan_name_5 = lv_label_create(ui_scan_ctr);
    lv_obj_set_pos(ui_scan_name_5, 58, 217);
    lv_obj_set_size(ui_scan_name_5, 250, 36);
    lv_label_set_text(ui_scan_name_5, "设备123abc");
    lv_label_set_long_mode(ui_scan_name_5, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_scan_name_5, 0);
    lv_label_set_text_sel_end(ui_scan_name_5, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_scan_name_5, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_scan_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_scan_name_5, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_scan_name_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_scan_name_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_scan_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_scan_name_5, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_scan_name_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_scan_name_5, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_scan_name_5, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_scan_name_5, font_ARIALUNI_24, "ARIALUNI", 24);
lv_obj_set_style_text_color(ui_scan_name_5, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_scan_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_scan_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_scan_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_scan_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_scan_name_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_scan_name_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_scan_name_5, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_scan_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_scan_name_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_scan_name_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_scan_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_scan_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_scan_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_scan_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_scan_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_scan_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_scan_name_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_scan_name_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_scan_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_scan_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_scan_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_scan_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_scan_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_scan_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_scan_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_scan_name_5, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_scan_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_scan_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_scan_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_scan_behend ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: scan_behend */
    ui_scan_behend = app_ui_optimize_txtimg_create(ui_scan_ctr);
    lv_obj_set_pos(ui_scan_behend, 25, 275);
    lv_obj_set_size(ui_scan_behend, 130, 44);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_scan_behend, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_scan_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_scan_behend, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_scan_behend, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_scan_behend, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_scan_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_scan_behend, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_scan_behend, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_scan_behend, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_scan_behend, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_scan_behend, font_HuaWenHuPo_24, "HuaWenHuPo", 24);
lv_obj_set_style_text_color(ui_scan_behend, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_scan_behend, "上一页");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_scan_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_scan_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_scan_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_scan_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_scan_behend, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_scan_behend, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_scan_behend, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_scan_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_scan_behend, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_scan_behend, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_scan_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_scan_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_scan_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_scan_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_scan_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_scan_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_scan_behend, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_scan_behend, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_scan_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_scan_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_scan_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_scan_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_scan_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_scan_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_scan_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_scan_behend, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_scan_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_scan_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_scan_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_scan_next ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: scan_next */
    ui_scan_next = app_ui_optimize_txtimg_create(ui_scan_ctr);
    lv_obj_set_pos(ui_scan_next, 190, 275);
    lv_obj_set_size(ui_scan_next, 130, 44);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_scan_next, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_scan_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_scan_next, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_scan_next, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_scan_next, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_scan_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_scan_next, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_scan_next, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_scan_next, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_scan_next, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_scan_next, font_HuaWenHuPo_24, "HuaWenHuPo", 24);
lv_obj_set_style_text_color(ui_scan_next, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_scan_next, "下一页");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_scan_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_scan_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_scan_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_scan_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_scan_next, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_scan_next, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_scan_next, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_scan_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_scan_next, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_scan_next, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_scan_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_scan_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_scan_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_scan_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_scan_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_scan_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_scan_next, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_scan_next, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_scan_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_scan_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_scan_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_scan_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_scan_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_scan_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_scan_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_scan_next, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_scan_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_scan_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_scan_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_phone_ctr ===== */
    /* ---- 基础属性 ---- */
    /* 创建对象: phone_ctr */
    ui_phone_ctr = lv_obj_create(parent);
    lv_obj_set_pos(ui_phone_ctr, 227, 73);
    lv_obj_set_size(ui_phone_ctr, 345, 340);
    lv_obj_add_flag(ui_phone_ctr, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_scrollbar_mode(ui_phone_ctr, LV_SCROLLBAR_MODE_OFF);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phone_ctr, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phone_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phone_ctr, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phone_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phone_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phone_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phone_ctr, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phone_ctr, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phone_ctr, lv_color_hex(0xE0E0E0), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phone_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phone_ctr, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phone_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phone_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phone_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phone_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phone_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phone_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phone_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phone_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_phone_ctr, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_phone_ctr, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phone_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phone_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phone_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phone_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phone_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phone_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_dev_1 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_dev_1 */
    ui_phon_dev_1 = app_ui_optimize_txtimg_create(ui_phone_ctr);
    lv_obj_set_pos(ui_phon_dev_1, 5, 45);
    lv_obj_set_size(ui_phon_dev_1, 50, 36);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_dev_1, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_dev_1, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_dev_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_dev_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_dev_1, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_dev_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_dev_1, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_dev_1, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_dev_1, font_montserratMedium_24, "montserratMedium", 24);
    lv_obj_set_style_text_color(ui_phon_dev_1, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_phon_dev_1, "dev:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_dev_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_dev_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_dev_1, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_dev_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_dev_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_dev_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_dev_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_dev_1, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_dev_2 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_dev_2 */
    ui_phon_dev_2 = app_ui_optimize_txtimg_create(ui_phone_ctr);
    lv_obj_set_pos(ui_phon_dev_2, 5, 88);
    lv_obj_set_size(ui_phon_dev_2, 50, 36);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_dev_2, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_dev_2, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_dev_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_dev_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_dev_2, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_dev_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_dev_2, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_dev_2, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_dev_2, font_montserratMedium_24, "montserratMedium", 24);
    lv_obj_set_style_text_color(ui_phon_dev_2, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_phon_dev_2, "dev:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_dev_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_dev_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_dev_2, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_dev_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_dev_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_dev_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_dev_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_dev_2, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_dev_3 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_dev_3 */
    ui_phon_dev_3 = app_ui_optimize_txtimg_create(ui_phone_ctr);
    lv_obj_set_pos(ui_phon_dev_3, 5, 131);
    lv_obj_set_size(ui_phon_dev_3, 50, 36);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_dev_3, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_dev_3, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_dev_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_dev_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_dev_3, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_dev_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_dev_3, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_dev_3, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_dev_3, font_montserratMedium_24, "montserratMedium", 24);
    lv_obj_set_style_text_color(ui_phon_dev_3, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_phon_dev_3, "dev:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_dev_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_dev_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_dev_3, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_dev_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_dev_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_dev_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_dev_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_dev_3, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_dev_4 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_dev_4 */
    ui_phon_dev_4 = app_ui_optimize_txtimg_create(ui_phone_ctr);
    lv_obj_set_pos(ui_phon_dev_4, 5, 174);
    lv_obj_set_size(ui_phon_dev_4, 50, 36);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_dev_4, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_dev_4, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_dev_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_dev_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_dev_4, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_dev_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_dev_4, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_dev_4, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_dev_4, font_montserratMedium_24, "montserratMedium", 24);
    lv_obj_set_style_text_color(ui_phon_dev_4, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_phon_dev_4, "dev:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_dev_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_dev_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_dev_4, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_dev_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_dev_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_dev_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_dev_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_dev_4, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_dev_5 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_dev_5 */
    ui_phon_dev_5 = app_ui_optimize_txtimg_create(ui_phone_ctr);
    lv_obj_set_pos(ui_phon_dev_5, 5, 217);
    lv_obj_set_size(ui_phon_dev_5, 50, 36);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_dev_5, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_dev_5, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_dev_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_dev_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_dev_5, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_dev_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_dev_5, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_dev_5, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_dev_5, font_montserratMedium_24, "montserratMedium", 24);
    lv_obj_set_style_text_color(ui_phon_dev_5, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_phon_dev_5, "dev:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_dev_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_dev_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_dev_5, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_dev_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_dev_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_dev_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_dev_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_dev_5, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_tile ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_tile */
    ui_phon_tile = app_ui_optimize_txtimg_create(ui_phone_ctr);
    lv_obj_set_pos(ui_phon_tile, 82, 5);
    lv_obj_set_size(ui_phon_tile, 180, 32);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_tile, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_tile, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_tile, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_tile, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_tile, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_tile, font_HuaWenHuPo_24, "HuaWenHuPo", 24);
    lv_obj_set_style_text_color(ui_phon_tile, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_phon_tile, "通讯录");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_tile, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_tile, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_name_1 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_name_1 */
    ui_phon_name_1 = lv_label_create(ui_phone_ctr);
    lv_obj_set_pos(ui_phon_name_1, 58, 45);
    lv_obj_set_size(ui_phon_name_1, 250, 36);
    lv_label_set_text(ui_phon_name_1, "设备123abc");
    lv_label_set_long_mode(ui_phon_name_1, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_phon_name_1, 0);
    lv_label_set_text_sel_end(ui_phon_name_1, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_name_1, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_name_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_name_1, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_name_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_name_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_name_1, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_name_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_name_1, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_name_1, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_name_1, font_ARIALUNI_24, "ARIALUNI", 24);
    lv_obj_set_style_text_color(ui_phon_name_1, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_name_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_name_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_name_1, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_name_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_name_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_name_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_name_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_name_1, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_name_2 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_name_2 */
    ui_phon_name_2 = lv_label_create(ui_phone_ctr);
    lv_obj_set_pos(ui_phon_name_2, 58, 88);
    lv_obj_set_size(ui_phon_name_2, 250, 36);
    lv_label_set_text(ui_phon_name_2, "设备123abc");
    lv_label_set_long_mode(ui_phon_name_2, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_phon_name_2, 0);
    lv_label_set_text_sel_end(ui_phon_name_2, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_name_2, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_name_2, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_name_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_name_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_name_2, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_name_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_name_2, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_name_2, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_name_2, font_ARIALUNI_24, "ARIALUNI", 24);
    lv_obj_set_style_text_color(ui_phon_name_2, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_name_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_name_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_name_2, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_name_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_name_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_name_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_name_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_name_2, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_name_3 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_name_3 */
    ui_phon_name_3 = lv_label_create(ui_phone_ctr);
    lv_obj_set_pos(ui_phon_name_3, 58, 131);
    lv_obj_set_size(ui_phon_name_3, 250, 36);
    lv_label_set_text(ui_phon_name_3, "设备123abc");
    lv_label_set_long_mode(ui_phon_name_3, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_phon_name_3, 0);
    lv_label_set_text_sel_end(ui_phon_name_3, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_name_3, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_name_3, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_name_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_name_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_name_3, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_name_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_name_3, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_name_3, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_name_3, font_ARIALUNI_24, "ARIALUNI", 24);
    lv_obj_set_style_text_color(ui_phon_name_3, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_name_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_name_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_name_3, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_name_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_name_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_name_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_name_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_name_3, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_name_4 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_name_4 */
    ui_phon_name_4 = lv_label_create(ui_phone_ctr);
    lv_obj_set_pos(ui_phon_name_4, 58, 174);
    lv_obj_set_size(ui_phon_name_4, 250, 36);
    lv_label_set_text(ui_phon_name_4, "设备123abc");
    lv_label_set_long_mode(ui_phon_name_4, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_phon_name_4, 0);
    lv_label_set_text_sel_end(ui_phon_name_4, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_name_4, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_name_4, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_name_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_name_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_name_4, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_name_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_name_4, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_name_4, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_name_4, font_ARIALUNI_24, "ARIALUNI", 24);
    lv_obj_set_style_text_color(ui_phon_name_4, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_name_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_name_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_name_4, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_name_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_name_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_name_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_name_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_name_4, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_name_5 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_name_5 */
    ui_phon_name_5 = lv_label_create(ui_phone_ctr);
    lv_obj_set_pos(ui_phon_name_5, 58, 217);
    lv_obj_set_size(ui_phon_name_5, 250, 36);
    lv_label_set_text(ui_phon_name_5, "设备123abc");
    lv_label_set_long_mode(ui_phon_name_5, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_phon_name_5, 0);
    lv_label_set_text_sel_end(ui_phon_name_5, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_name_5, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_name_5, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_name_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_name_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_name_5, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_name_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_name_5, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_name_5, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_name_5, font_ARIALUNI_24, "ARIALUNI", 24);
    lv_obj_set_style_text_color(ui_phon_name_5, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_name_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_name_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_name_5, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_name_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_name_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_name_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_name_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_name_5, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_behend ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_behend */
    ui_phon_behend = app_ui_optimize_txtimg_create(ui_phone_ctr);
    lv_obj_set_pos(ui_phon_behend, 25, 275);
    lv_obj_set_size(ui_phon_behend, 130, 44);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_behend, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_behend, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_behend, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_behend, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_behend, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_behend, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_behend, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_behend, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_behend, font_HuaWenHuPo_24, "HuaWenHuPo", 24);
    lv_obj_set_style_text_color(ui_phon_behend, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_phon_behend, "上一页");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_behend, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_behend, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_behend, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_behend, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_behend, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_behend, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_behend, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_behend, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_next ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_next */
    ui_phon_next = app_ui_optimize_txtimg_create(ui_phone_ctr);
    lv_obj_set_pos(ui_phon_next, 190, 275);
    lv_obj_set_size(ui_phon_next, 130, 44);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_next, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_next, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_next, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_next, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_next, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_next, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_next, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_next, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_next, font_HuaWenHuPo_24, "HuaWenHuPo", 24);
    lv_obj_set_style_text_color(ui_phon_next, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_phon_next, "下一页");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_next, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_next, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_next, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_next, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_next, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_next, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_next, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_next, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_phone_hist_ctr ===== */
    /* ---- 基础属性 ---- */
    /* 创建对象: phone_hist_ctr */
    ui_phone_hist_ctr = lv_obj_create(parent);
    lv_obj_set_pos(ui_phone_hist_ctr, 227, 73);
    lv_obj_set_size(ui_phone_hist_ctr, 345, 340);
    lv_obj_add_flag(ui_phone_hist_ctr, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_scrollbar_mode(ui_phone_hist_ctr, LV_SCROLLBAR_MODE_OFF);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phone_hist_ctr, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phone_hist_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phone_hist_ctr, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phone_hist_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phone_hist_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phone_hist_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phone_hist_ctr, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phone_hist_ctr, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phone_hist_ctr, lv_color_hex(0xE0E0E0), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phone_hist_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phone_hist_ctr, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phone_hist_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phone_hist_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phone_hist_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phone_hist_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phone_hist_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phone_hist_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phone_hist_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phone_hist_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_phone_hist_ctr, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_phone_hist_ctr, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phone_hist_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phone_hist_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phone_hist_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phone_hist_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phone_hist_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phone_hist_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_his_dev_1 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_his_dev_1 */
    ui_phon_his_dev_1 = app_ui_optimize_txtimg_create(ui_phone_hist_ctr);
    lv_obj_set_pos(ui_phon_his_dev_1, 5, 45);
    lv_obj_set_size(ui_phon_his_dev_1, 50, 36);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_his_dev_1, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_his_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_his_dev_1, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_his_dev_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_his_dev_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_his_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_his_dev_1, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_his_dev_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_his_dev_1, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_his_dev_1, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_his_dev_1, font_montserratMedium_24, "montserratMedium", 24);
    lv_obj_set_style_text_color(ui_phon_his_dev_1, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_phon_his_dev_1, "dev:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_his_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_his_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_his_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_his_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_his_dev_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_his_dev_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_his_dev_1, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_his_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_his_dev_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_his_dev_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_his_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_his_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_his_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_his_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_his_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_his_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_his_dev_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_his_dev_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_his_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_his_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_his_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_his_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_his_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_his_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_his_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_his_dev_1, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_his_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_his_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_his_dev_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_his_dev_2 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_his_dev_2 */
    ui_phon_his_dev_2 = app_ui_optimize_txtimg_create(ui_phone_hist_ctr);
    lv_obj_set_pos(ui_phon_his_dev_2, 5, 88);
    lv_obj_set_size(ui_phon_his_dev_2, 50, 36);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_his_dev_2, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_his_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_his_dev_2, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_his_dev_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_his_dev_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_his_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_his_dev_2, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_his_dev_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_his_dev_2, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_his_dev_2, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_his_dev_2, font_montserratMedium_24, "montserratMedium", 24);
    lv_obj_set_style_text_color(ui_phon_his_dev_2, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_phon_his_dev_2, "dev:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_his_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_his_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_his_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_his_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_his_dev_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_his_dev_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_his_dev_2, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_his_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_his_dev_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_his_dev_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_his_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_his_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_his_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_his_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_his_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_his_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_his_dev_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_his_dev_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_his_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_his_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_his_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_his_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_his_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_his_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_his_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_his_dev_2, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_his_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_his_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_his_dev_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_his_dev_3 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_his_dev_3 */
    ui_phon_his_dev_3 = app_ui_optimize_txtimg_create(ui_phone_hist_ctr);
    lv_obj_set_pos(ui_phon_his_dev_3, 5, 131);
    lv_obj_set_size(ui_phon_his_dev_3, 50, 36);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_his_dev_3, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_his_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_his_dev_3, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_his_dev_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_his_dev_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_his_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_his_dev_3, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_his_dev_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_his_dev_3, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_his_dev_3, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_his_dev_3, font_montserratMedium_24, "montserratMedium", 24);
    lv_obj_set_style_text_color(ui_phon_his_dev_3, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_phon_his_dev_3, "dev:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_his_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_his_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_his_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_his_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_his_dev_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_his_dev_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_his_dev_3, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_his_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_his_dev_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_his_dev_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_his_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_his_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_his_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_his_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_his_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_his_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_his_dev_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_his_dev_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_his_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_his_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_his_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_his_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_his_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_his_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_his_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_his_dev_3, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_his_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_his_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_his_dev_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_his_dev_4 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_his_dev_4 */
    ui_phon_his_dev_4 = app_ui_optimize_txtimg_create(ui_phone_hist_ctr);
    lv_obj_set_pos(ui_phon_his_dev_4, 5, 174);
    lv_obj_set_size(ui_phon_his_dev_4, 50, 36);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_his_dev_4, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_his_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_his_dev_4, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_his_dev_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_his_dev_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_his_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_his_dev_4, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_his_dev_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_his_dev_4, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_his_dev_4, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_his_dev_4, font_montserratMedium_24, "montserratMedium", 24);
    lv_obj_set_style_text_color(ui_phon_his_dev_4, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_phon_his_dev_4, "dev:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_his_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_his_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_his_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_his_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_his_dev_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_his_dev_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_his_dev_4, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_his_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_his_dev_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_his_dev_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_his_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_his_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_his_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_his_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_his_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_his_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_his_dev_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_his_dev_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_his_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_his_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_his_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_his_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_his_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_his_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_his_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_his_dev_4, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_his_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_his_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_his_dev_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_his_dev_5 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_his_dev_5 */
    ui_phon_his_dev_5 = app_ui_optimize_txtimg_create(ui_phone_hist_ctr);
    lv_obj_set_pos(ui_phon_his_dev_5, 5, 217);
    lv_obj_set_size(ui_phon_his_dev_5, 50, 36);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_his_dev_5, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_his_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_his_dev_5, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_his_dev_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_his_dev_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_his_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_his_dev_5, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_his_dev_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_his_dev_5, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_his_dev_5, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_his_dev_5, font_montserratMedium_24, "montserratMedium", 24);
    lv_obj_set_style_text_color(ui_phon_his_dev_5, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_phon_his_dev_5, "dev:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_his_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_his_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_his_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_his_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_his_dev_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_his_dev_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_his_dev_5, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_his_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_his_dev_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_his_dev_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_his_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_his_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_his_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_his_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_his_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_his_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_his_dev_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_his_dev_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_his_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_his_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_his_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_his_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_his_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_his_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_his_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_his_dev_5, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_his_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_his_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_his_dev_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_his_tile ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_his_tile */
    ui_phon_his_tile = app_ui_optimize_txtimg_create(ui_phone_hist_ctr);
    lv_obj_set_pos(ui_phon_his_tile, 82, 5);
    lv_obj_set_size(ui_phon_his_tile, 180, 32);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_his_tile, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_his_tile, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_his_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_his_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_his_tile, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_his_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_his_tile, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_his_tile, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_his_tile, font_HuaWenHuPo_24, "HuaWenHuPo", 24);
    lv_obj_set_style_text_color(ui_phon_his_tile, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_phon_his_tile, "通话记录");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_his_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_his_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_his_tile, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_his_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_his_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_his_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_his_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_his_tile, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_his_name_1 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_his_name_1 */
    ui_phon_his_name_1 = lv_label_create(ui_phone_hist_ctr);
    lv_obj_set_pos(ui_phon_his_name_1, 58, 45);
    lv_obj_set_size(ui_phon_his_name_1, 250, 36);
    lv_label_set_text(ui_phon_his_name_1, "设备123abc");
    lv_label_set_long_mode(ui_phon_his_name_1, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_phon_his_name_1, 0);
    lv_label_set_text_sel_end(ui_phon_his_name_1, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_his_name_1, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_his_name_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_his_name_1, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_his_name_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_his_name_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_his_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_his_name_1, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_his_name_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_his_name_1, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_his_name_1, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_his_name_1, font_ARIALUNI_24, "ARIALUNI", 24);
    lv_obj_set_style_text_color(ui_phon_his_name_1, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_his_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_his_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_his_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_his_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_his_name_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_his_name_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_his_name_1, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_his_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_his_name_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_his_name_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_his_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_his_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_his_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_his_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_his_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_his_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_his_name_1, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_his_name_1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_his_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_his_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_his_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_his_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_his_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_his_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_his_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_his_name_1, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_his_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_his_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_his_name_1, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_his_name_2 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_his_name_2 */
    ui_phon_his_name_2 = lv_label_create(ui_phone_hist_ctr);
    lv_obj_set_pos(ui_phon_his_name_2, 58, 88);
    lv_obj_set_size(ui_phon_his_name_2, 250, 36);
    lv_label_set_text(ui_phon_his_name_2, "设备123abc");
    lv_label_set_long_mode(ui_phon_his_name_2, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_phon_his_name_2, 0);
    lv_label_set_text_sel_end(ui_phon_his_name_2, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_his_name_2, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_his_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_his_name_2, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_his_name_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_his_name_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_his_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_his_name_2, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_his_name_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_his_name_2, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_his_name_2, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_his_name_2, font_ARIALUNI_24, "ARIALUNI", 24);
    lv_obj_set_style_text_color(ui_phon_his_name_2, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_his_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_his_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_his_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_his_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_his_name_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_his_name_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_his_name_2, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_his_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_his_name_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_his_name_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_his_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_his_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_his_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_his_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_his_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_his_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_his_name_2, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_his_name_2, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_his_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_his_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_his_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_his_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_his_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_his_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_his_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_his_name_2, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_his_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_his_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_his_name_2, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_his_name_3 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_his_name_3 */
    ui_phon_his_name_3 = lv_label_create(ui_phone_hist_ctr);
    lv_obj_set_pos(ui_phon_his_name_3, 58, 131);
    lv_obj_set_size(ui_phon_his_name_3, 250, 36);
    lv_label_set_text(ui_phon_his_name_3, "设备123abc");
    lv_label_set_long_mode(ui_phon_his_name_3, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_phon_his_name_3, 0);
    lv_label_set_text_sel_end(ui_phon_his_name_3, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_his_name_3, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_his_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_his_name_3, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_his_name_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_his_name_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_his_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_his_name_3, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_his_name_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_his_name_3, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_his_name_3, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_his_name_3, font_ARIALUNI_24, "ARIALUNI", 24);
    lv_obj_set_style_text_color(ui_phon_his_name_3, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_his_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_his_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_his_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_his_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_his_name_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_his_name_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_his_name_3, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_his_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_his_name_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_his_name_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_his_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_his_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_his_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_his_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_his_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_his_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_his_name_3, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_his_name_3, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_his_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_his_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_his_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_his_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_his_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_his_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_his_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_his_name_3, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_his_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_his_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_his_name_3, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_his_name_4 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_his_name_4 */
    ui_phon_his_name_4 = lv_label_create(ui_phone_hist_ctr);
    lv_obj_set_pos(ui_phon_his_name_4, 58, 174);
    lv_obj_set_size(ui_phon_his_name_4, 250, 36);
    lv_label_set_text(ui_phon_his_name_4, "设备123abc");
    lv_label_set_long_mode(ui_phon_his_name_4, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_phon_his_name_4, 0);
    lv_label_set_text_sel_end(ui_phon_his_name_4, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_his_name_4, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_his_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_his_name_4, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_his_name_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_his_name_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_his_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_his_name_4, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_his_name_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_his_name_4, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_his_name_4, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_his_name_4, font_ARIALUNI_24, "ARIALUNI", 24);
    lv_obj_set_style_text_color(ui_phon_his_name_4, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_his_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_his_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_his_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_his_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_his_name_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_his_name_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_his_name_4, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_his_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_his_name_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_his_name_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_his_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_his_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_his_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_his_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_his_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_his_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_his_name_4, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_his_name_4, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_his_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_his_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_his_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_his_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_his_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_his_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_his_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_his_name_4, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_his_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_his_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_his_name_4, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_his_name_5 ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_his_name_5 */
    ui_phon_his_name_5 = lv_label_create(ui_phone_hist_ctr);
    lv_obj_set_pos(ui_phon_his_name_5, 58, 217);
    lv_obj_set_size(ui_phon_his_name_5, 250, 36);
    lv_label_set_text(ui_phon_his_name_5, "设备123abc");
    lv_label_set_long_mode(ui_phon_his_name_5, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_phon_his_name_5, 0);
    lv_label_set_text_sel_end(ui_phon_his_name_5, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_his_name_5, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_his_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_his_name_5, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_his_name_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_his_name_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_his_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_his_name_5, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_his_name_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_his_name_5, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_his_name_5, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_his_name_5, font_ARIALUNI_24, "ARIALUNI", 24);
    lv_obj_set_style_text_color(ui_phon_his_name_5, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_his_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_his_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_his_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_his_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_his_name_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_his_name_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_his_name_5, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_his_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_his_name_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_his_name_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_his_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_his_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_his_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_his_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_his_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_his_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_his_name_5, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_his_name_5, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_his_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_his_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_his_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_his_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_his_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_his_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_his_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_his_name_5, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_his_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_his_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_his_name_5, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_his_behend ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_his_behend */
    ui_phon_his_behend = app_ui_optimize_txtimg_create(ui_phone_hist_ctr);
    lv_obj_set_pos(ui_phon_his_behend, 25, 275);
    lv_obj_set_size(ui_phon_his_behend, 130, 44);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_his_behend, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_his_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_his_behend, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_his_behend, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_his_behend, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_his_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_his_behend, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_his_behend, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_his_behend, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_his_behend, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_his_behend, font_HuaWenHuPo_24, "HuaWenHuPo", 24);
    lv_obj_set_style_text_color(ui_phon_his_behend, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_phon_his_behend, "上一页");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_his_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_his_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_his_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_his_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_his_behend, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_his_behend, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_his_behend, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_his_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_his_behend, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_his_behend, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_his_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_his_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_his_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_his_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_his_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_his_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_his_behend, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_his_behend, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_his_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_his_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_his_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_his_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_his_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_his_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_his_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_his_behend, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_his_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_his_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_his_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_phon_his_next ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: phon_his_next */
    ui_phon_his_next = app_ui_optimize_txtimg_create(ui_phone_hist_ctr);
    lv_obj_set_pos(ui_phon_his_next, 190, 275);
    lv_obj_set_size(ui_phon_his_next, 130, 44);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_phon_his_next, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_phon_his_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_phon_his_next, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_phon_his_next, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_phon_his_next, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_phon_his_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_phon_his_next, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_phon_his_next, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_phon_his_next, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_phon_his_next, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_phon_his_next, font_HuaWenHuPo_24, "HuaWenHuPo", 24);
    lv_obj_set_style_text_color(ui_phon_his_next, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_phon_his_next, "下一页");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_phon_his_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_phon_his_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_phon_his_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_phon_his_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_phon_his_next, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_phon_his_next, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_phon_his_next, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_phon_his_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_phon_his_next, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_phon_his_next, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_phon_his_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_phon_his_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_phon_his_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_phon_his_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_phon_his_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_phon_his_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_phon_his_next, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_phon_his_next, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_phon_his_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_phon_his_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_phon_his_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_phon_his_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_phon_his_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_phon_his_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_phon_his_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_phon_his_next, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_phon_his_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_phon_his_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_phon_his_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_musc_ctr ===== */
    /* ---- 基础属性 ---- */
    /* 创建对象: musc_ctr */
    ui_musc_ctr = lv_obj_create(parent);
    lv_obj_set_pos(ui_musc_ctr, 238, 67);
    lv_obj_set_size(ui_musc_ctr, 327, 194);
    lv_obj_add_flag(ui_musc_ctr, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_scrollbar_mode(ui_musc_ctr, LV_SCROLLBAR_MODE_OFF);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_musc_ctr, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_musc_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_musc_ctr, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_musc_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_musc_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_musc_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_musc_ctr, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_musc_ctr, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_musc_ctr, lv_color_hex(0xE0E0E0), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_musc_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_musc_ctr, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_musc_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_musc_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_musc_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_musc_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_musc_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_musc_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_musc_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_musc_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_musc_ctr, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_musc_ctr, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_musc_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_musc_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_musc_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_musc_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_musc_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_musc_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_musc_name ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: musc_name */
    ui_musc_name = app_ui_optimize_txtimg_create(ui_musc_ctr);
    lv_obj_set_pos(ui_musc_name, 16, 8);
    lv_obj_set_size(ui_musc_name, 66, 23);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_musc_name, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_musc_name, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_musc_name, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_musc_name, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_musc_name, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_musc_name, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_musc_name, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_musc_name, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_musc_name, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_musc_name, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_musc_name, font_HuaWenHuPo_24, "HuaWenHuPo", 24);
    lv_obj_set_style_text_color(ui_musc_name, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_musc_name, "歌名:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_musc_name, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_musc_name, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_musc_name, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_musc_name, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_musc_name, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_musc_name, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_musc_name, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_musc_name, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_musc_name, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_musc_name, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_musc_name, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_musc_name, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_musc_name, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_musc_name, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_musc_name, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_musc_name, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_musc_name, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_musc_name, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_musc_name, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_musc_name, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_musc_name, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_musc_name, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_musc_name, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_musc_name, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_musc_name, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_musc_name, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_musc_name, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_musc_name, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_musc_name, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_musc_text ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: musc_text */
    ui_musc_text = app_ui_optimize_txtimg_create(ui_musc_ctr);
    lv_obj_set_pos(ui_musc_text, 115, -16);
    lv_obj_set_size(ui_musc_text, 63, 17);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_musc_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_musc_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_musc_text, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_musc_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_musc_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_musc_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_musc_text, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_musc_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_musc_text, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_musc_text, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_musc_text, font_HuaWenHuPo_14, "HuaWenHuPo", 14);
    lv_obj_set_style_text_color(ui_musc_text, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_musc_text, "歌曲");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_musc_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_musc_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_musc_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_musc_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_musc_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_musc_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_musc_text, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_musc_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_musc_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_musc_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_musc_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_musc_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_musc_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_musc_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_musc_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_musc_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_musc_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_musc_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_musc_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_musc_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_musc_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_musc_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_musc_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_musc_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_musc_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_musc_text, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_musc_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_musc_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_musc_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_musc_lyrics_text ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: musc_lyrics_text */
    ui_musc_lyrics_text = lv_label_create(ui_musc_ctr);
    lv_obj_set_pos(ui_musc_lyrics_text, 79, 76);
    lv_obj_set_size(ui_musc_lyrics_text, 187, 25);
    lv_label_set_text(ui_musc_lyrics_text, "如果我爱你，那就爱你");
    lv_label_set_long_mode(ui_musc_lyrics_text, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_label_set_text_sel_start(ui_musc_lyrics_text, 0);
    lv_label_set_text_sel_end(ui_musc_lyrics_text, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_musc_lyrics_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_musc_lyrics_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_musc_lyrics_text, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_musc_lyrics_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_musc_lyrics_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_musc_lyrics_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_musc_lyrics_text, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_musc_lyrics_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_musc_lyrics_text, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_musc_lyrics_text, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_musc_lyrics_text, font_HuaWenHuPo_24, "HuaWenHuPo", 24);
    lv_obj_set_style_text_color(ui_musc_lyrics_text, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_musc_lyrics_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_musc_lyrics_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_musc_lyrics_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_musc_lyrics_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_musc_lyrics_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_musc_lyrics_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_musc_lyrics_text, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_musc_lyrics_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_musc_lyrics_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_musc_lyrics_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_musc_lyrics_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_musc_lyrics_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_musc_lyrics_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_musc_lyrics_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_musc_lyrics_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_musc_lyrics_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_musc_lyrics_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_musc_lyrics_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_musc_lyrics_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_musc_lyrics_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_musc_lyrics_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_musc_lyrics_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_musc_lyrics_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_musc_lyrics_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_musc_lyrics_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_musc_lyrics_text, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_musc_lyrics_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_musc_lyrics_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_musc_lyrics_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_musc_behend ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: musc_behend */
    ui_musc_behend = app_ui_optimize_txtimg_create(ui_musc_ctr);
    lv_obj_set_pos(ui_musc_behend, 32, 142);
    lv_obj_set_size(ui_musc_behend, 47, 19);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_musc_behend, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_musc_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_musc_behend, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_musc_behend, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_musc_behend, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_musc_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_musc_behend, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_musc_behend, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_musc_behend, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_musc_behend, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_musc_behend, font_HuaWenHuPo_14, "HuaWenHuPo", 14);
    lv_obj_set_style_text_color(ui_musc_behend, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_musc_behend, "上一曲");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_musc_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_musc_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_musc_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_musc_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_musc_behend, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_musc_behend, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_musc_behend, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_musc_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_musc_behend, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_musc_behend, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_musc_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_musc_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_musc_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_musc_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_musc_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_musc_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_musc_behend, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_musc_behend, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_musc_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_musc_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_musc_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_musc_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_musc_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_musc_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_musc_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_musc_behend, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_musc_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_musc_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_musc_behend, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_musc_next ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: musc_next */
    ui_musc_next = app_ui_optimize_txtimg_create(ui_musc_ctr);
    lv_obj_set_pos(ui_musc_next, 219, 142);
    lv_obj_set_size(ui_musc_next, 47, 19);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_musc_next, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_musc_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_musc_next, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_musc_next, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_musc_next, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_musc_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_musc_next, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_musc_next, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_musc_next, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_musc_next, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_musc_next, font_HuaWenHuPo_14, "HuaWenHuPo", 14);
    lv_obj_set_style_text_color(ui_musc_next, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_musc_next, "下一曲");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_musc_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_musc_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_musc_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_musc_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_musc_next, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_musc_next, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_musc_next, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_musc_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_musc_next, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_musc_next, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_musc_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_musc_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_musc_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_musc_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_musc_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_musc_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_musc_next, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_musc_next, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_musc_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_musc_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_musc_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_musc_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_musc_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_musc_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_musc_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_musc_next, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_musc_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_musc_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_musc_next, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_musc_lyrics ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: musc_lyrics */
    ui_musc_lyrics = app_ui_optimize_txtimg_create(ui_musc_ctr);
    lv_obj_set_pos(ui_musc_lyrics, 15, 78);
    lv_obj_set_size(ui_musc_lyrics, 64, 32);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_musc_lyrics, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_musc_lyrics, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_musc_lyrics, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_musc_lyrics, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_musc_lyrics, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_musc_lyrics, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_musc_lyrics, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_musc_lyrics, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_musc_lyrics, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_musc_lyrics, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_musc_lyrics, font_HuaWenHuPo_24, "HuaWenHuPo", 24);
    lv_obj_set_style_text_color(ui_musc_lyrics, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_musc_lyrics, "歌词:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_musc_lyrics, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_musc_lyrics, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_musc_lyrics, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_musc_lyrics, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_musc_lyrics, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_musc_lyrics, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_musc_lyrics, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_musc_lyrics, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_musc_lyrics, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_musc_lyrics, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_musc_lyrics, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_musc_lyrics, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_musc_lyrics, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_musc_lyrics, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_musc_lyrics, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_musc_lyrics, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_musc_lyrics, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_musc_lyrics, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_musc_lyrics, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_musc_lyrics, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_musc_lyrics, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_musc_lyrics, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_musc_lyrics, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_musc_lyrics, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_musc_lyrics, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_musc_lyrics, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_musc_lyrics, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_musc_lyrics, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_musc_lyrics, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_musc_name_text ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: musc_name_text */
    ui_musc_name_text = lv_label_create(ui_musc_ctr);
    lv_obj_set_pos(ui_musc_name_text, 87, 8);
    lv_obj_set_size(ui_musc_name_text, 165, 27);
    lv_label_set_text(ui_musc_name_text, "死了都要爱");
    lv_label_set_long_mode(ui_musc_name_text, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_musc_name_text, 0);
    lv_label_set_text_sel_end(ui_musc_name_text, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_musc_name_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_musc_name_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_musc_name_text, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_musc_name_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_musc_name_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_musc_name_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_musc_name_text, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_musc_name_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_musc_name_text, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_musc_name_text, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_musc_name_text, font_HuaWenHuPo_24, "HuaWenHuPo", 24);
    lv_obj_set_style_text_color(ui_musc_name_text, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_musc_name_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_musc_name_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_musc_name_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_musc_name_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_musc_name_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_musc_name_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_musc_name_text, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_musc_name_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_musc_name_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_musc_name_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_musc_name_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_musc_name_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_musc_name_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_musc_name_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_musc_name_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_musc_name_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_musc_name_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_musc_name_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_musc_name_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_musc_name_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_musc_name_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_musc_name_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_musc_name_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_musc_name_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_musc_name_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_musc_name_text, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_musc_name_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_musc_name_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_musc_name_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_ear_ctr ===== */
    /* ---- 基础属性 ---- */
    /* 创建对象: ear_ctr */
    ui_ear_ctr = lv_obj_create(parent);
    lv_obj_set_pos(ui_ear_ctr, 237, 71);
    lv_obj_set_size(ui_ear_ctr, 327, 194);
    lv_obj_add_flag(ui_ear_ctr, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_scrollbar_mode(ui_ear_ctr, LV_SCROLLBAR_MODE_OFF);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_ear_ctr, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_ear_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_ear_ctr, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_ear_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_ear_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_ear_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_ear_ctr, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_ear_ctr, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_ear_ctr, lv_color_hex(0xE0E0E0), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_ear_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_ear_ctr, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_ear_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_ear_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_ear_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_ear_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_ear_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_ear_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_ear_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_ear_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_ear_ctr, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_ear_ctr, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_ear_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_ear_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_ear_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_ear_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_ear_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_ear_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_ear_title ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: ear_title */
    ui_ear_title = app_ui_optimize_txtimg_create(ui_ear_ctr);
    lv_obj_set_pos(ui_ear_title, 102, -13);
    lv_obj_set_size(ui_ear_title, 78, 17);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_ear_title, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_ear_title, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_ear_title, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_ear_title, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_ear_title, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_ear_title, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_ear_title, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_ear_title, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_ear_title, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_ear_title, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_ear_title, font_HuaWenHuPo_14, "HuaWenHuPo", 14);
    lv_obj_set_style_text_color(ui_ear_title, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_ear_title, "双耳机对讲");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_ear_title, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_ear_title, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_ear_title, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_ear_title, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_ear_title, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_ear_title, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_ear_title, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_ear_title, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_ear_title, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_ear_title, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_ear_title, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_ear_title, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_ear_title, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_ear_title, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_ear_title, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_ear_title, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_ear_title, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_ear_title, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_ear_title, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_ear_title, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_ear_title, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_ear_title, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_ear_title, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_ear_title, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_ear_title, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_ear_title, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_ear_title, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_ear_title, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_ear_title, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_ear_exp ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: ear_exp */
    ui_ear_exp = app_ui_optimize_txtimg_create(ui_ear_ctr);
    lv_obj_set_pos(ui_ear_exp, 45, 109);
    lv_obj_set_size(ui_ear_exp, 223, 16);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_ear_exp, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_ear_exp, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_ear_exp, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_ear_exp, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_ear_exp, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_ear_exp, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_ear_exp, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_ear_exp, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_ear_exp, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_ear_exp, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_ear_exp, font_HuaWenHuPo_14, "HuaWenHuPo", 14);
    lv_obj_set_style_text_color(ui_ear_exp, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_ear_exp, "请连接两个耳机长按上键开启对讲");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_ear_exp, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_ear_exp, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_ear_exp, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_ear_exp, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_ear_exp, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_ear_exp, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_ear_exp, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_ear_exp, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_ear_exp, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_ear_exp, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_ear_exp, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_ear_exp, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_ear_exp, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_ear_exp, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_ear_exp, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_ear_exp, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_ear_exp, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_ear_exp, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_ear_exp, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_ear_exp, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_ear_exp, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_ear_exp, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_ear_exp, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_ear_exp, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_ear_exp, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_ear_exp, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_ear_exp, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_ear_exp, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_ear_exp, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_ear_switch ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: ear_switch */
    ui_ear_switch = lv_label_create(ui_ear_ctr);
    lv_obj_set_pos(ui_ear_switch, 102, 43);
    lv_obj_set_size(ui_ear_switch, 82, 25);
    lv_label_set_text(ui_ear_switch, "已开启");
    lv_label_set_long_mode(ui_ear_switch, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_ear_switch, 0);
    lv_label_set_text_sel_end(ui_ear_switch, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_ear_switch, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_ear_switch, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_ear_switch, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_ear_switch, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_ear_switch, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_ear_switch, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_ear_switch, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_ear_switch, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_ear_switch, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_ear_switch, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_ear_switch, font_HuaWenHuPo_24, "HuaWenHuPo", 24);
    lv_obj_set_style_text_color(ui_ear_switch, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底界面: 字体宏强制白色, 恢复深色 */
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_ear_switch, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_ear_switch, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_ear_switch, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_ear_switch, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_ear_switch, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_ear_switch, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_ear_switch, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_ear_switch, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_ear_switch, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_ear_switch, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_ear_switch, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_ear_switch, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_ear_switch, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_ear_switch, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_ear_switch, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_ear_switch, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_ear_switch, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_ear_switch, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_ear_switch, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_ear_switch, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_ear_switch, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_ear_switch, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_ear_switch, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_ear_switch, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_ear_switch, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_ear_switch, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_ear_switch, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_ear_switch, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_ear_switch, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_seting_ctr ===== */
    /* ---- 基础属性 ---- */
    /* 创建对象: seting_ctr */
    ui_seting_ctr = lv_obj_create(parent);
    lv_obj_set_pos(ui_seting_ctr, 237, 67);
    lv_obj_set_size(ui_seting_ctr, 326, 207);
    lv_obj_add_flag(ui_seting_ctr, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_scrollbar_mode(ui_seting_ctr, LV_SCROLLBAR_MODE_OFF);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_seting_ctr, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_seting_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_seting_ctr, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_seting_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_seting_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_seting_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_seting_ctr, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_seting_ctr, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_seting_ctr, lv_color_hex(0xE0E0E0), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_seting_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_seting_ctr, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_seting_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_seting_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_seting_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_seting_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_seting_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_seting_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_seting_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_seting_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_seting_ctr, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_seting_ctr, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_seting_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_seting_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_seting_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_seting_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_seting_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_seting_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_seting_tile ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: seting_tile */
    ui_seting_tile = app_ui_optimize_txtimg_create(ui_seting_ctr);
    lv_obj_set_pos(ui_seting_tile, 94, -11);
    lv_obj_set_size(ui_seting_tile, 74, 34);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_seting_tile, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_seting_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_seting_tile, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_seting_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_seting_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_seting_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_seting_tile, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_seting_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_seting_tile, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_seting_tile, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_seting_tile, font_HuaWenHuPo_32, "HuaWenHuPo", 32);
    lv_obj_set_style_text_color(ui_seting_tile, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底菜单: 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_seting_tile, "设置");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_seting_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_seting_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_seting_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_seting_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_seting_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_seting_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_seting_tile, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_seting_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_seting_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_seting_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_seting_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_seting_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_seting_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_seting_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_seting_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_seting_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_seting_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_seting_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_seting_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_seting_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_seting_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_seting_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_seting_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_seting_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_seting_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_seting_tile, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_seting_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_seting_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_seting_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_seting_scan_tile ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: seting_scan_tile */
    ui_seting_scan_tile = app_ui_optimize_txtimg_create(ui_seting_ctr);
    lv_obj_set_pos(ui_seting_scan_tile, 86, 25);
    lv_obj_set_size(ui_seting_scan_tile, 112, 30);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_seting_scan_tile, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_seting_scan_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_seting_scan_tile, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_seting_scan_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_seting_scan_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_seting_scan_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_seting_scan_tile, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_seting_scan_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_seting_scan_tile, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_seting_scan_tile, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_seting_scan_tile, font_HuaWenHuPo_24, "HuaWenHuPo", 24);
    lv_obj_set_style_text_color(ui_seting_scan_tile, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底菜单: 字体宏强制白色, 这里恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_seting_scan_tile, "扫描结果");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_seting_scan_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_seting_scan_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_seting_scan_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_seting_scan_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_seting_scan_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_seting_scan_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_seting_scan_tile, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_seting_scan_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_seting_scan_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_seting_scan_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_seting_scan_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_seting_scan_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_seting_scan_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_seting_scan_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_seting_scan_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_seting_scan_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_seting_scan_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_seting_scan_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_seting_scan_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_seting_scan_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_seting_scan_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_seting_scan_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_seting_scan_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_seting_scan_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_seting_scan_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_seting_scan_tile, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_seting_scan_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_seting_scan_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_seting_scan_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_seting_phone_tile ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: seting_phone_tile */
    ui_seting_phone_tile = app_ui_optimize_txtimg_create(ui_seting_ctr);
    lv_obj_set_pos(ui_seting_phone_tile, 86, 57);
    lv_obj_set_size(ui_seting_phone_tile, 112, 30);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_seting_phone_tile, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_seting_phone_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_seting_phone_tile, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_seting_phone_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_seting_phone_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_seting_phone_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_seting_phone_tile, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_seting_phone_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_seting_phone_tile, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_seting_phone_tile, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_seting_phone_tile, font_HuaWenHuPo_24, "HuaWenHuPo", 24);
    lv_obj_set_style_text_color(ui_seting_phone_tile, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底菜单: 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_seting_phone_tile, "通讯录");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_seting_phone_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_seting_phone_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_seting_phone_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_seting_phone_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_seting_phone_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_seting_phone_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_seting_phone_tile, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_seting_phone_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_seting_phone_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_seting_phone_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_seting_phone_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_seting_phone_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_seting_phone_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_seting_phone_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_seting_phone_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_seting_phone_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_seting_phone_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_seting_phone_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_seting_phone_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_seting_phone_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_seting_phone_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_seting_phone_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_seting_phone_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_seting_phone_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_seting_phone_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_seting_phone_tile, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_seting_phone_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_seting_phone_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_seting_phone_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_seting_phone_his_tile ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: seting_phone_his_tile */
    ui_seting_phone_his_tile = app_ui_optimize_txtimg_create(ui_seting_ctr);
    lv_obj_set_pos(ui_seting_phone_his_tile, 84, 87);
    lv_obj_set_size(ui_seting_phone_his_tile, 114, 30);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_seting_phone_his_tile, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_seting_phone_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_seting_phone_his_tile, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_seting_phone_his_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_seting_phone_his_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_seting_phone_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_seting_phone_his_tile, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_seting_phone_his_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_seting_phone_his_tile, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_seting_phone_his_tile, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_seting_phone_his_tile, font_HuaWenHuPo_24, "HuaWenHuPo", 24);
    lv_obj_set_style_text_color(ui_seting_phone_his_tile, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底菜单: 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_seting_phone_his_tile, "通话记录");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_seting_phone_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_seting_phone_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_seting_phone_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_seting_phone_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_seting_phone_his_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_seting_phone_his_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_seting_phone_his_tile, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_seting_phone_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_seting_phone_his_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_seting_phone_his_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_seting_phone_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_seting_phone_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_seting_phone_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_seting_phone_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_seting_phone_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_seting_phone_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_seting_phone_his_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_seting_phone_his_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_seting_phone_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_seting_phone_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_seting_phone_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_seting_phone_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_seting_phone_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_seting_phone_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_seting_phone_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_seting_phone_his_tile, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_seting_phone_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_seting_phone_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_seting_phone_his_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_seting_musc_tile ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: seting_musc_tile */
    ui_seting_musc_tile = app_ui_optimize_txtimg_create(ui_seting_ctr);
    lv_obj_set_pos(ui_seting_musc_tile, 86, 121);
    lv_obj_set_size(ui_seting_musc_tile, 114, 30);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_seting_musc_tile, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_seting_musc_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_seting_musc_tile, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_seting_musc_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_seting_musc_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_seting_musc_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_seting_musc_tile, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_seting_musc_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_seting_musc_tile, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_seting_musc_tile, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_seting_musc_tile, font_HuaWenHuPo_24, "HuaWenHuPo", 24);
    lv_obj_set_style_text_color(ui_seting_musc_tile, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底菜单: 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_seting_musc_tile, "歌曲");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_seting_musc_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_seting_musc_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_seting_musc_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_seting_musc_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_seting_musc_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_seting_musc_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_seting_musc_tile, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_seting_musc_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_seting_musc_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_seting_musc_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_seting_musc_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_seting_musc_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_seting_musc_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_seting_musc_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_seting_musc_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_seting_musc_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_seting_musc_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_seting_musc_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_seting_musc_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_seting_musc_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_seting_musc_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_seting_musc_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_seting_musc_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_seting_musc_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_seting_musc_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_seting_musc_tile, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_seting_musc_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_seting_musc_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_seting_musc_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_seting_ear_tile ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: seting_ear_tile */
    ui_seting_ear_tile = app_ui_optimize_txtimg_create(ui_seting_ctr);
    lv_obj_set_pos(ui_seting_ear_tile, 86, 154);
    lv_obj_set_size(ui_seting_ear_tile, 114, 30);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_seting_ear_tile, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_seting_ear_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_seting_ear_tile, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_seting_ear_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_seting_ear_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_seting_ear_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_seting_ear_tile, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_seting_ear_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_seting_ear_tile, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_seting_ear_tile, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_seting_ear_tile, font_HuaWenHuPo_24, "HuaWenHuPo", 24);
    lv_obj_set_style_text_color(ui_seting_ear_tile, lv_color_hex(0x212121), LV_PART_MAIN | LV_STATE_DEFAULT);  /* 白底菜单: 恢复深色 */
    app_ui_optimize_txtimg_set_text(ui_seting_ear_tile, "对讲");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_seting_ear_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_seting_ear_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_seting_ear_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_seting_ear_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_seting_ear_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_seting_ear_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_seting_ear_tile, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_seting_ear_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_seting_ear_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_seting_ear_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_seting_ear_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_seting_ear_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_seting_ear_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_seting_ear_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_seting_ear_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_seting_ear_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_seting_ear_tile, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_seting_ear_tile, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_seting_ear_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_seting_ear_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_seting_ear_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_seting_ear_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_seting_ear_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_seting_ear_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_seting_ear_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_seting_ear_tile, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_seting_ear_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_seting_ear_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_seting_ear_tile, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_left_zh ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: left_zh */
    ui_left_zh = lv_img_create(parent);
    lv_obj_set_pos(ui_left_zh, 108, 268);
    lv_obj_set_size(ui_left_zh, 11, 43);
    /* ---- 核心属性 ---- */
    hmi_img_load_and_set(ui_left_zh, &s_ptr_dsc, "/RES/img_ui_7_11x43.bin");
    lv_img_set_zoom(ui_left_zh, 256);
    lv_img_set_pivot(ui_left_zh, 5, -58);
    lv_img_set_angle(ui_left_zh, 3100);
    lv_img_set_offset_x(ui_left_zh, 0);
    lv_img_set_offset_y(ui_left_zh, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_left_zh, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_left_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_left_zh, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_left_zh, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_left_zh, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_left_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_left_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_left_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_left_zh, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_left_zh, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_left_zh, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_left_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_left_zh, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_left_zh, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_left_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_left_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_left_zh, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_left_zh, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_left_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_left_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_left_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_left_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_left_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_left_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_left_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_left_zh, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_left_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_left_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_left_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_right_zh ===== */
    /* ---- 基础属性 ---- */
    /* 创建图片: right_zh */
    ui_right_zh = lv_img_create(parent);
    lv_obj_set_pos(ui_right_zh, 679, 271);
    lv_obj_set_size(ui_right_zh, 11, 43);
    /* ---- 核心属性 ---- */
    hmi_img_load_and_set(ui_right_zh, &s_ptr_dsc, "/RES/img_ui_7_11x43.bin");  /* 与左指针共用 dsc */
    lv_img_set_zoom(ui_right_zh, 256);
    lv_img_set_pivot(ui_right_zh, 5, -58);
    lv_img_set_angle(ui_right_zh, 1800);
    lv_img_set_offset_x(ui_right_zh, 0);
    lv_img_set_offset_y(ui_right_zh, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_right_zh, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_right_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_right_zh, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_right_zh, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_right_zh, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_right_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_right_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_right_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_right_zh, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_right_zh, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_right_zh, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_right_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_right_zh, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_right_zh, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_right_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_right_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_right_zh, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_right_zh, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_right_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_right_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_right_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_right_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_right_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_right_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_right_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_right_zh, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_right_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_right_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_right_zh, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_two_point_cpu_ctr ===== */
    /* ---- 基础属性 ---- */
    /* 创建对象: two_point_cpu_ctr */
    ui_two_point_cpu_ctr = lv_obj_create(parent);
    lv_obj_set_pos(ui_two_point_cpu_ctr, 7, 349);
    lv_obj_set_size(ui_two_point_cpu_ctr, 145, 83);
    lv_obj_set_scrollbar_mode(ui_two_point_cpu_ctr, LV_SCROLLBAR_MODE_OFF);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_two_point_cpu_ctr, lv_color_hex(0xFF0000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_two_point_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_two_point_cpu_ctr, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_two_point_cpu_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_two_point_cpu_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_two_point_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_two_point_cpu_ctr, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_two_point_cpu_ctr, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_two_point_cpu_ctr, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_two_point_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_two_point_cpu_ctr, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_two_point_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_two_point_cpu_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_two_point_cpu_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_two_point_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_two_point_cpu_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_two_point_cpu_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_two_point_cpu_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_two_point_cpu_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_two_point_cpu_ctr, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_two_point_cpu_ctr, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_two_point_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_two_point_cpu_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_two_point_cpu_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_two_point_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_two_point_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_two_point_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_two_point_fps ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: two_point__fps */
    ui_two_point_fps = app_ui_optimize_txtimg_create(ui_two_point_cpu_ctr);
    lv_obj_set_pos(ui_two_point_fps, -7, -11);
    lv_obj_set_size(ui_two_point_fps, 52, 31);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_two_point_fps, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_two_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_two_point_fps, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_two_point_fps, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_two_point_fps, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_two_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_two_point_fps, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_two_point_fps, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_two_point_fps, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_two_point_fps, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_two_point_fps, font_arial_24, "arial", 24);
    app_ui_optimize_txtimg_set_text(ui_two_point_fps, "fps:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_two_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_two_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_two_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_two_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_two_point_fps, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_two_point_fps, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_two_point_fps, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_two_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_two_point_fps, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_two_point_fps, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_two_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_two_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_two_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_two_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_two_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_two_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_two_point_fps, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_two_point_fps, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_two_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_two_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_two_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_two_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_two_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_two_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_two_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_two_point_fps, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_two_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_two_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_two_point_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_two_point_cpu ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: two_point__cpu */
    ui_two_point_cpu = app_ui_optimize_txtimg_create(ui_two_point_cpu_ctr);
    lv_obj_set_pos(ui_two_point_cpu, -12, 20);
    lv_obj_set_size(ui_two_point_cpu, 52, 31);
    /* txtimg: long_mode not applicable */
    /* txtimg: text_sel not applicable */
    /* txtimg: text_sel not applicable */
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_two_point_cpu, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_two_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_two_point_cpu, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_two_point_cpu, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_two_point_cpu, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_two_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_two_point_cpu, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_two_point_cpu, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_two_point_cpu, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_two_point_cpu, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_two_point_cpu, font_arial_24, "arial", 24);
    app_ui_optimize_txtimg_set_text(ui_two_point_cpu, "cpu:");
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_two_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_two_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_two_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_two_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_two_point_cpu, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_two_point_cpu, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_two_point_cpu, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_two_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_two_point_cpu, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_two_point_cpu, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_two_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_two_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_two_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_two_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_two_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_two_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_two_point_cpu, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_two_point_cpu, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_two_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_two_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_two_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_two_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_two_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_two_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_two_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_two_point_cpu, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_two_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_two_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_two_point_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_two_point_fps_text ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: two_point__fps_text */
    ui_two_point_fps_text = lv_label_create(ui_two_point_cpu_ctr);
    lv_obj_set_pos(ui_two_point_fps_text, 45, -11);
    lv_obj_set_size(ui_two_point_fps_text, 63, 31);
    lv_label_set_text(ui_two_point_fps_text, "100%");
    lv_label_set_long_mode(ui_two_point_fps_text, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_two_point_fps_text, 0);
    lv_label_set_text_sel_end(ui_two_point_fps_text, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_two_point_fps_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_two_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_two_point_fps_text, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_two_point_fps_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_two_point_fps_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_two_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_two_point_fps_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_two_point_fps_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_two_point_fps_text, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_two_point_fps_text, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_two_point_fps_text, font_arial_24, "arial", 24);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_two_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_two_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_two_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_two_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_two_point_fps_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_two_point_fps_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_two_point_fps_text, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_two_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_two_point_fps_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_two_point_fps_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_two_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_two_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_two_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_two_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_two_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_two_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_two_point_fps_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_two_point_fps_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_two_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_two_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_two_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_two_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_two_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_two_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_two_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_two_point_fps_text, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_two_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_two_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_two_point_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_two_point_cpu_text ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: two_point__cpu_text */
    ui_two_point_cpu_text = lv_label_create(ui_two_point_cpu_ctr);
    lv_obj_set_pos(ui_two_point_cpu_text, 45, 20);
    lv_obj_set_size(ui_two_point_cpu_text, 63, 31);
    lv_label_set_text(ui_two_point_cpu_text, "100%");
    lv_label_set_long_mode(ui_two_point_cpu_text, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_two_point_cpu_text, 0);
    lv_label_set_text_sel_end(ui_two_point_cpu_text, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_two_point_cpu_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_two_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_two_point_cpu_text, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_two_point_cpu_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_two_point_cpu_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_two_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_two_point_cpu_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_two_point_cpu_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_two_point_cpu_text, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_two_point_cpu_text, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_two_point_cpu_text, font_arial_24, "arial", 24);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_two_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_two_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_two_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_two_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_two_point_cpu_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_two_point_cpu_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_two_point_cpu_text, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_two_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_two_point_cpu_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_two_point_cpu_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_two_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_two_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_two_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_two_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_two_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_two_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_two_point_cpu_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_two_point_cpu_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_two_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_two_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_two_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_two_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_two_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_two_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_two_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_two_point_cpu_text, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_two_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_two_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_two_point_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ---- 登记控件句柄到页面句柄集合 ---- */
    g_widgets_two_point_page.ui_main_page = ui_main_page;
    g_widgets_two_point_page.ui_left_rpm_b = ui_left_rpm_b;
    g_widgets_two_point_page.ui_right_rpm_b = ui_right_rpm_b;
    g_widgets_two_point_page.ui_left_car = ui_left_car;
    g_widgets_two_point_page.ui_right_car = ui_right_car;
    g_widgets_two_point_page.ui_left_arc = ui_left_arc;
    g_widgets_two_point_page.ui_right_arc = ui_right_arc;
    g_widgets_two_point_page.ui_image_16 = ui_image_16;
    g_widgets_two_point_page.ui_image_16_copy1 = ui_image_16_copy1;
    g_widgets_two_point_page.ui_mai_car = ui_mai_car;
    g_widgets_two_point_page.ui_image_18 = ui_image_18;
    g_widgets_two_point_page.ui_left_pepol = ui_left_pepol;
    g_widgets_two_point_page.ui_right_pepol = ui_right_pepol;
    g_widgets_two_point_page.ui_container_8 = ui_container_8;
    g_widgets_two_point_page.ui_two_point_left_led = ui_two_point_left_led;
    g_widgets_two_point_page.ui_two_point_right_led = ui_two_point_right_led;
    g_widgets_two_point_page.ui_image_20 = ui_image_20;
    g_widgets_two_point_page.ui_image_21 = ui_image_21;
    g_widgets_two_point_page.ui_two_point_set_seting = ui_two_point_set_seting;
    g_widgets_two_point_page.ui_image_23 = ui_image_23;
    g_widgets_two_point_page.ui_two_point_set_nv = ui_two_point_set_nv;
    g_widgets_two_point_page.ui_two_point_set_car = ui_two_point_set_car;
    g_widgets_two_point_page.ui_two_point_time_text = ui_two_point_time_text;
    g_widgets_two_point_page.ui_label_9 = ui_label_9;
    g_widgets_two_point_page.ui_label_9_copy1 = ui_label_9_copy1;
    g_widgets_two_point_page.ui_label_10 = ui_label_10;
    g_widgets_two_point_page.ui_label_8_copy1 = ui_label_8_copy1;
    g_widgets_two_point_page.ui_trap_a = ui_trap_a;
    g_widgets_two_point_page.ui_trap_a_text = ui_trap_a_text;
    g_widgets_two_point_page.ui_trap_a_uint = ui_trap_a_uint;
    g_widgets_two_point_page.ui_odo = ui_odo;
    g_widgets_two_point_page.ui_odo_text = ui_odo_text;
    g_widgets_two_point_page.ui_odo_uint = ui_odo_uint;
    g_widgets_two_point_page.ui_trap_b = ui_trap_b;
    g_widgets_two_point_page.ui_trap_b_text = ui_trap_b_text;
    g_widgets_two_point_page.ui_trap_b_uint = ui_trap_b_uint;
    g_widgets_two_point_page.ui_scan_ctr = ui_scan_ctr;
    g_widgets_two_point_page.ui_scan_dev_1 = ui_scan_dev_1;
    g_widgets_two_point_page.ui_scan_dev_2 = ui_scan_dev_2;
    g_widgets_two_point_page.ui_scan_dev_3 = ui_scan_dev_3;
    g_widgets_two_point_page.ui_scan_dev_4 = ui_scan_dev_4;
    g_widgets_two_point_page.ui_scan_dev_5 = ui_scan_dev_5;
    g_widgets_two_point_page.ui_scan_dev_tile = ui_scan_dev_tile;
    g_widgets_two_point_page.ui_scan_name_1 = ui_scan_name_1;
    g_widgets_two_point_page.ui_scan_name_2 = ui_scan_name_2;
    g_widgets_two_point_page.ui_scan_name_3 = ui_scan_name_3;
    g_widgets_two_point_page.ui_scan_name_4 = ui_scan_name_4;
    g_widgets_two_point_page.ui_scan_name_5 = ui_scan_name_5;
    g_widgets_two_point_page.ui_scan_behend = ui_scan_behend;
    g_widgets_two_point_page.ui_scan_next = ui_scan_next;
    g_widgets_two_point_page.ui_phone_ctr = ui_phone_ctr;
    g_widgets_two_point_page.ui_phon_dev_1 = ui_phon_dev_1;
    g_widgets_two_point_page.ui_phon_dev_2 = ui_phon_dev_2;
    g_widgets_two_point_page.ui_phon_dev_3 = ui_phon_dev_3;
    g_widgets_two_point_page.ui_phon_dev_4 = ui_phon_dev_4;
    g_widgets_two_point_page.ui_phon_dev_5 = ui_phon_dev_5;
    g_widgets_two_point_page.ui_phon_tile = ui_phon_tile;
    g_widgets_two_point_page.ui_phon_name_1 = ui_phon_name_1;
    g_widgets_two_point_page.ui_phon_name_2 = ui_phon_name_2;
    g_widgets_two_point_page.ui_phon_name_3 = ui_phon_name_3;
    g_widgets_two_point_page.ui_phon_name_4 = ui_phon_name_4;
    g_widgets_two_point_page.ui_phon_name_5 = ui_phon_name_5;
    g_widgets_two_point_page.ui_phon_behend = ui_phon_behend;
    g_widgets_two_point_page.ui_phon_next = ui_phon_next;
    g_widgets_two_point_page.ui_phone_hist_ctr = ui_phone_hist_ctr;
    g_widgets_two_point_page.ui_phon_his_dev_1 = ui_phon_his_dev_1;
    g_widgets_two_point_page.ui_phon_his_dev_2 = ui_phon_his_dev_2;
    g_widgets_two_point_page.ui_phon_his_dev_3 = ui_phon_his_dev_3;
    g_widgets_two_point_page.ui_phon_his_dev_4 = ui_phon_his_dev_4;
    g_widgets_two_point_page.ui_phon_his_dev_5 = ui_phon_his_dev_5;
    g_widgets_two_point_page.ui_phon_his_tile = ui_phon_his_tile;
    g_widgets_two_point_page.ui_phon_his_name_1 = ui_phon_his_name_1;
    g_widgets_two_point_page.ui_phon_his_name_2 = ui_phon_his_name_2;
    g_widgets_two_point_page.ui_phon_his_name_3 = ui_phon_his_name_3;
    g_widgets_two_point_page.ui_phon_his_name_4 = ui_phon_his_name_4;
    g_widgets_two_point_page.ui_phon_his_name_5 = ui_phon_his_name_5;
    g_widgets_two_point_page.ui_phon_his_behend = ui_phon_his_behend;
    g_widgets_two_point_page.ui_phon_his_next = ui_phon_his_next;
    g_widgets_two_point_page.ui_musc_ctr = ui_musc_ctr;
    g_widgets_two_point_page.ui_musc_name = ui_musc_name;
    g_widgets_two_point_page.ui_musc_text = ui_musc_text;
    g_widgets_two_point_page.ui_musc_lyrics_text = ui_musc_lyrics_text;
    g_widgets_two_point_page.ui_musc_behend = ui_musc_behend;
    g_widgets_two_point_page.ui_musc_next = ui_musc_next;
    g_widgets_two_point_page.ui_musc_lyrics = ui_musc_lyrics;
    g_widgets_two_point_page.ui_musc_name_text = ui_musc_name_text;
    g_widgets_two_point_page.ui_ear_ctr = ui_ear_ctr;
    g_widgets_two_point_page.ui_ear_title = ui_ear_title;
    g_widgets_two_point_page.ui_ear_exp = ui_ear_exp;
    g_widgets_two_point_page.ui_ear_switch = ui_ear_switch;
    g_widgets_two_point_page.ui_seting_ctr = ui_seting_ctr;
    g_widgets_two_point_page.ui_seting_tile = ui_seting_tile;
    g_widgets_two_point_page.ui_seting_scan_tile = ui_seting_scan_tile;
    g_widgets_two_point_page.ui_seting_phone_tile = ui_seting_phone_tile;
    g_widgets_two_point_page.ui_seting_phone_his_tile = ui_seting_phone_his_tile;
    g_widgets_two_point_page.ui_seting_musc_tile = ui_seting_musc_tile;
    g_widgets_two_point_page.ui_seting_ear_tile = ui_seting_ear_tile;
    g_widgets_two_point_page.ui_left_zh = ui_left_zh;
    g_widgets_two_point_page.ui_right_zh = ui_right_zh;
    g_widgets_two_point_page.ui_two_point_cpu_ctr = ui_two_point_cpu_ctr;
    g_widgets_two_point_page.ui_two_point_fps = ui_two_point_fps;
    g_widgets_two_point_page.ui_two_point_cpu = ui_two_point_cpu;
    g_widgets_two_point_page.ui_two_point_fps_text = ui_two_point_fps_text;
    g_widgets_two_point_page.ui_two_point_cpu_text = ui_two_point_cpu_text;
}

/* two_point_page 页面事件创建函数: 透传当前页容器 parent 给事件聚合初始化函数 */
void two_point_page_event_create(lv_obj_t * parent)
{
    /* 透传当前页容器 parent: 页面级事件需注册在页面容器上 */
    events_init_two_point_page(parent);
}

/* two_point_page 页面事件销毁函数: 接口对称(事件随容器销毁由LVGL自动回收, 无需手动反注册) */
void two_point_page_event_destroy(lv_obj_t * parent)
{
    /* 页面事件通过 lv_obj_add_event_cb 注册在页面容器 parent 上; */
    /* 卸载时 hmi_page_unload 会 lv_obj_del(parent), LVGL 析构自动 lv_event_remove_all 回收事件, 此处无需操作 */
    LV_UNUSED(parent);
    /* 清空本页控件句柄集合, 避免变量联动访问已销毁控件的悬空指针 */
    hmi_widgets_two_point_page_clear();
}
