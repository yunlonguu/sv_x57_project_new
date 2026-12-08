#include "log_page.h"
#include "../var/hmi_var.h"
#include "../var/hmi_resource.h"
#include "../var/hmi_widgets.h"
#include "../event/log_page_events.h"
#include "../page/hmi_page_manager.h"
#include "../var/hmi_language.h"

/* ===== 轮播/开机动画 JPG 序列 (控件在此创建, 帧数据由逻辑层 app_animation_page 取用) ===== */
static const char * s_log_an_imgs[LOG_PAGE_ANIM_FRAME_CNT] = {
    "/RES/img_ui_97_800x300.jpg",  "/RES/img_ui_98_800x300.jpg",  "/RES/img_ui_99_800x300.jpg",
    "/RES/img_ui_100_800x300.jpg", "/RES/img_ui_101_800x300.jpg", "/RES/img_ui_103_800x300.jpg",
    "/RES/img_ui_105_800x300.jpg", "/RES/img_ui_108_800x300.jpg", "/RES/img_ui_110_800x300.jpg",
    "/RES/img_ui_114_800x300.jpg", "/RES/img_ui_118_800x300.jpg", "/RES/img_ui_120_800x300.jpg",
    "/RES/img_ui_123_800x300.jpg", "/RES/img_ui_125_800x300.jpg", "/RES/img_ui_127_800x300.jpg",
    "/RES/img_ui_129_800x300.jpg", "/RES/img_ui_131_800x300.jpg", "/RES/img_ui_133_800x300.jpg",
    "/RES/img_ui_135_800x300.jpg", "/RES/img_ui_138_800x300.jpg", "/RES/img_ui_140_800x300.jpg",
    "/RES/img_ui_141_800x300.jpg", "/RES/img_ui_142_800x300.jpg", "/RES/img_ui_143_800x300.jpg",
    "/RES/img_ui_144_800x300.jpg", "/RES/img_ui_146_800x300.jpg", "/RES/img_ui_150_800x300.jpg",
    "/RES/img_ui_153_800x300.jpg", "/RES/img_ui_155_800x300.jpg", "/RES/img_ui_157_800x300.jpg",
    "/RES/img_ui_161_800x300.jpg", "/RES/img_ui_163_800x300.jpg", "/RES/img_ui_165_800x300.jpg",
    "/RES/img_ui_168_800x300.jpg", "/RES/img_ui_172_800x300.jpg", "/RES/img_ui_173_800x300.jpg",
    "/RES/img_ui_174_800x300.jpg", "/RES/img_ui_176_800x300.jpg", "/RES/img_ui_178_800x300.jpg",
};

const char *log_page_anim_get_frame(uint32_t idx)
{
    if (idx >= LOG_PAGE_ANIM_FRAME_CNT) idx = 0U;
    return s_log_an_imgs[idx];
}

/* log_page 页面创建函数: 在parent容器中创建所有控件 */
void log_page_create(lv_obj_t * parent)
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

    /* ===== 控件: ui_log_an ===== */
    /* ---- 基础属性 ---- */
    /* 创建动画图片: log_an */
    ui_log_an = lv_img_create(parent);           /* LVGL 8.3: animimg 不支持文件路径, 用 lv_img */
    lv_obj_set_pos(ui_log_an, 0, 100);
    lv_obj_set_size(ui_log_an, 800, 300);
    /* ---- 核心属性 ---- */
    /* [死机修复] 不在此设置 JPG 源:
       开机动画由 app_animation_page 的 lv_seqimg 播放 JPG。若这里 ui_log_an
       也 set_src(JPG路径), 会有两个 lv_img 同时解码 JPG 路径, image cache=1
       时互相挤掉 decoder dsc → decoder_close/lv_sjpg_cleanup 野指针 → HardFault。
       ui_log_an 仅作为容器占位, JPG 解码全部交给 seqimg。 */
    lv_img_set_offset_x(ui_log_an, 0);
    lv_img_set_offset_y(ui_log_an, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_log_an, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_log_an, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_log_an, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_log_an, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_log_an, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_log_an, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_log_an, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_log_an, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_log_an, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_log_an, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_log_an, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_log_an, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_log_an, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_log_an, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_log_an, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_log_an, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_log_an, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_log_an, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_log_an, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_log_an, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_log_an, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_log_an, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_log_an, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_log_an, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_log_an, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_log_an, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_log_an, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_log_an, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_log_an, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ===== 控件: ui_cpu_ctr ===== */
    /* ---- 基础属性 ---- */
    /* 创建对象: cpu_ctr */
    ui_cpu_ctr = lv_obj_create(parent);
    lv_obj_set_pos(ui_cpu_ctr, 8, 12);
    lv_obj_set_size(ui_cpu_ctr, 145, 83);
    lv_obj_set_scrollbar_mode(ui_cpu_ctr, LV_SCROLLBAR_MODE_OFF);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_cpu_ctr, lv_color_hex(0xFF0000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_cpu_ctr, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_cpu_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_cpu_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_cpu_ctr, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_cpu_ctr, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_cpu_ctr, lv_color_hex(0xFF0000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_cpu_ctr, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_cpu_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_cpu_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_cpu_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_cpu_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_cpu_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_cpu_ctr, 20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_cpu_ctr, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_cpu_ctr, 11, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_cpu_ctr, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_cpu_ctr, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_cpu_ctr, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_fps ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: fps */
    ui_fps = lv_label_create(ui_cpu_ctr);
    lv_obj_set_pos(ui_fps, -7, -11);
    lv_obj_set_size(ui_fps, 52, 31);
    lv_label_set_text_static(ui_fps, "fps:");
    lv_label_set_long_mode(ui_fps, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_fps, 0);
    lv_label_set_text_sel_end(ui_fps, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_fps, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_fps, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_fps, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_fps, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_fps, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_fps, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_fps, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_fps, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_fps, font_arial_24, "arial", 24);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_fps, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_fps, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_fps, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_fps, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_fps, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_fps, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_fps, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_fps, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_fps, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_cpu ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: cpu */
    ui_cpu = lv_label_create(ui_cpu_ctr);
    lv_obj_set_pos(ui_cpu, -12, 20);
    lv_obj_set_size(ui_cpu, 52, 31);
    lv_label_set_text_static(ui_cpu, "cpu:");
    lv_label_set_long_mode(ui_cpu, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_cpu, 0);
    lv_label_set_text_sel_end(ui_cpu, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_cpu, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_cpu, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_cpu, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_cpu, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_cpu, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_cpu, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_cpu, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_cpu, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_cpu, font_arial_24, "arial", 24);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_cpu, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_cpu, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_cpu, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_cpu, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_cpu, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_cpu, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_cpu, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_cpu, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_cpu, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_fps_text ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: fps_text */
    ui_fps_text = lv_label_create(ui_cpu_ctr);
    lv_obj_set_pos(ui_fps_text, 45, -11);
    lv_obj_set_size(ui_fps_text, 63, 31);
    lv_label_set_text(ui_fps_text, "100%");
    lv_label_set_long_mode(ui_fps_text, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_fps_text, 0);
    lv_label_set_text_sel_end(ui_fps_text, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_fps_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_fps_text, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_fps_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_fps_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_fps_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_fps_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_fps_text, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_fps_text, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_fps_text, font_arial_24, "arial", 24);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_fps_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_fps_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_fps_text, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_fps_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_fps_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_fps_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_fps_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_fps_text, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_fps_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ===== 控件: ui_cpu_text ===== */
    /* ---- 基础属性 ---- */
    /* 创建标签: cpu_text */
    ui_cpu_text = lv_label_create(ui_cpu_ctr);
    lv_obj_set_pos(ui_cpu_text, 45, 20);
    lv_obj_set_size(ui_cpu_text, 63, 31);
    lv_label_set_text(ui_cpu_text, "100%");
    lv_label_set_long_mode(ui_cpu_text, LV_LABEL_LONG_WRAP);
    lv_label_set_text_sel_start(ui_cpu_text, 0);
    lv_label_set_text_sel_end(ui_cpu_text, 0);
    /* ---- [MAIN][DEFAULT] 背景 ---- */
    lv_obj_set_style_bg_color(ui_cpu_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_src(ui_cpu_text, NULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_opa(ui_cpu_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor(ui_cpu_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_img_recolor_opa(ui_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 字体 ---- */
    lv_obj_set_style_text_color(ui_cpu_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_cpu_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui_cpu_text, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_decor(ui_cpu_text, LV_TEXT_DECOR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    HMI_SET_FONT(ui_cpu_text, font_arial_24, "arial", 24);
    /* ---- [MAIN][DEFAULT] 间距 ---- */
    lv_obj_set_style_text_letter_space(ui_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 边框 ---- */
    lv_obj_set_style_radius(ui_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_cpu_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_cpu_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_cpu_text, LV_BORDER_SIDE_FULL, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 轮廓 ---- */
    lv_obj_set_style_outline_width(ui_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_color(ui_cpu_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_opa(ui_cpu_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_outline_pad(ui_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 内边距 ---- */
    lv_obj_set_style_pad_top(ui_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 阴影 ---- */
    lv_obj_set_style_shadow_width(ui_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui_cpu_text, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui_cpu_text, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* ---- [MAIN][DEFAULT] 变换 ---- */
    lv_obj_set_style_transform_width(ui_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_height(ui_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_x(ui_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_translate_y(ui_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_zoom(ui_cpu_text, 256, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_angle(ui_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_x(ui_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(ui_cpu_text, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ---- 登记控件句柄到页面句柄集合 ---- */
    g_widgets_log_page.ui_log_an = ui_log_an;
    g_widgets_log_page.ui_cpu_ctr = ui_cpu_ctr;
    g_widgets_log_page.ui_fps = ui_fps;
    g_widgets_log_page.ui_cpu = ui_cpu;
    g_widgets_log_page.ui_fps_text = ui_fps_text;
    g_widgets_log_page.ui_cpu_text = ui_cpu_text;
}

/* log_page 页面事件创建函数: 透传当前页容器 parent 给事件聚合初始化函数 */
void log_page_event_create(lv_obj_t * parent)
{
    /* 透传当前页容器 parent: 页面级事件需注册在页面容器上 */
    events_init_log_page(parent);
}

/* log_page 页面事件销毁函数: 接口对称(事件随容器销毁由LVGL自动回收, 无需手动反注册) */
void log_page_event_destroy(lv_obj_t * parent)
{
    /* 页面事件通过 lv_obj_add_event_cb 注册在页面容器 parent 上; */
    /* 卸载时 hmi_page_unload 会 lv_obj_del(parent), LVGL 析构自动 lv_event_remove_all 回收事件, 此处无需操作 */
    LV_UNUSED(parent);
    /* 清空本页控件句柄集合, 避免变量联动访问已销毁控件的悬空指针 */
    hmi_widgets_log_page_clear();
}
