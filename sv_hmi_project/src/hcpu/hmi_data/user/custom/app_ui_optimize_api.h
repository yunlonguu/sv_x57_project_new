#ifndef APP_UI_OPTIMIZE_API_H
#define APP_UI_OPTIMIZE_API_H

#include "lvgl.h"
#include "common_typedefs.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 图片预加载: 将图片资源一次性加载到 PSRAM, 后续复用 dsc
 * @param[in,out] dsc  图片描述符指针的指针; 为 NULL 时直接加载并返回
 * @param[in]     path 图片资源路径
 * @return 图片描述符; 加载失败返回 NULL
 * @note 同一个 dsc 非 NULL 时直接复用, 避免重复加载
 */
lv_img_dsc_t *app_ui_optimize_img_preload(lv_img_dsc_t **dsc, const char *path);

/**
 * @brief 图片预加载并设置到 lv_img 控件
 * @param[in]     img  目标控件; NULL 时只预加载
 * @param[in,out] dsc  图片描述符指针的指针; 复用已有 dsc
 * @param[in]     path 图片资源路径; 预加载失败时作为回退图源
 * @return 图片描述符; 加载失败返回 NULL
 */
lv_img_dsc_t *app_ui_optimize_img_set_src(lv_obj_t *img,
                                          lv_img_dsc_t **dsc,
                                          const char *path);

/**
 * @brief label 文本变化检测后设置
 * @param[in] label 目标 label; NULL 时直接返回
 * @param[in] text  新文本; NULL 时按空串处理
 * @return 1=实际设置, 0=未变化或参数无效
 */
sv_uint8_t app_ui_optimize_label_set_text_if_changed(lv_obj_t *label, const char *text);

/**
 * @brief 创建静态文本图片控件 (txtimg)
 * @param[in] parent 父容器
 * @return txtimg 控件; 创建失败返回 NULL
 */
lv_obj_t *app_ui_optimize_txtimg_create(lv_obj_t *parent);

/**
 * @brief 设置 txtimg 静态文本并拍照成图片
 * @param[in] txtimg txtimg 控件; NULL 时直接返回
 * @param[in] text   文本; NULL 时按空串处理
 */
void app_ui_optimize_txtimg_set_text(lv_obj_t *txtimg, const char *text);

/**
 * @brief 设置 txtimg 文本颜色并拍照成图片
 * @param[in] txtimg txtimg 控件; NULL 时直接返回
 * @param[in] text   文本; NULL 时按空串处理
 * @param[in] color  拍照文本颜色
 */
void app_ui_optimize_txtimg_set_text_color(lv_obj_t *txtimg,
                                           const char *text,
                                           lv_color_t color);

#ifdef __cplusplus
}
#endif

#endif /* APP_UI_OPTIMIZE_API_H */
