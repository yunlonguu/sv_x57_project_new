/**
 * @file app_ui_optimize_api.c
 * @brief UI 优化公共 API: 图片 PSRAM 预加载/复用, 文本变化检测, txtimg 静态文本
 *
 * 分层:
 *   page/xxx_page.c       页面控件创建
 *   custom/app_xxx_page.c 业务逻辑
 *   app_ui_optimize_api.c 公共 UI 优化接口(本文件)
 *
 * 目的:
 *   - 统一图片资源预加载和回退策略, 避免各页面重复实现
 *   - 统一 label 文本变化检测, 避免内容不变时无效重绘
 *   - 统一 txtimg 创建/拍照入口, 避免生成代码直接依赖底层控件
 */

#include "app_ui_optimize_api.h"
#include "../../../sv_app/app_fs.h"
#include "common_log.h"
#include "lvsf_txtimg.h"
#include <string.h>

lv_img_dsc_t *app_ui_optimize_img_preload(lv_img_dsc_t **dsc, const char *path)
{
    if ((dsc == SV_NULL) || (path == SV_NULL)) {
        return SV_NULL;
    }

    if (*dsc == SV_NULL) {
        *dsc = app_fs_img_load(path, APP_CACHE_REGION_PSRAM);
    }
    return *dsc;
}

lv_img_dsc_t *app_ui_optimize_img_set_src(lv_obj_t *img,
                                          lv_img_dsc_t **dsc,
                                          const char *path)
{
    lv_img_dsc_t *loaded;

    if ((dsc == SV_NULL) || (path == SV_NULL)) {
        return SV_NULL;
    }

    loaded = app_ui_optimize_img_preload(dsc, path);

    if (img == SV_NULL) {
        return loaded;
    }

    if (loaded != SV_NULL) {
        lv_img_set_src(img, loaded);
    } else {
        /* 预解码失败: 回退路径解码, 保证画面不缺失 */
        lv_img_set_src(img, path);
        SV_LOG_INFO("[UI_OPT] img preload fail, fallback to path: %s", path);
    }

    return loaded;
}

sv_uint8_t app_ui_optimize_label_set_text_if_changed(lv_obj_t *label, const char *text)
{
    const char *cur;

    if (label == SV_NULL) {
        return 0U;
    }
    if (text == SV_NULL) {
        text = "";
    }

    cur = lv_label_get_text(label);
    if ((cur != SV_NULL) && (strcmp(cur, text) == 0)) {
        return 0U;
    }

    lv_label_set_text(label, text);
    return 1U;
}

lv_obj_t *app_ui_optimize_txtimg_create(lv_obj_t *parent)
{
    return lv_txtimg_create(parent);
}

void app_ui_optimize_txtimg_set_text(lv_obj_t *txtimg, const char *text)
{
    if (txtimg == SV_NULL) {
        return;
    }
    if (text == SV_NULL) {
        text = "";
    }
    (void)lv_txtimg_set_txt_line(txtimg, text);
}

void app_ui_optimize_txtimg_set_text_color(lv_obj_t *txtimg,
                                           const char *text,
                                           lv_color_t color)
{
    if (txtimg == SV_NULL) {
        return;
    }
    lv_obj_set_style_text_color(txtimg, color, LV_PART_MAIN | LV_STATE_DEFAULT);
    app_ui_optimize_txtimg_set_text(txtimg, text);
}
