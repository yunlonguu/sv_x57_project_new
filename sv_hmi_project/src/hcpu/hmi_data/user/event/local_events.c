#include "local_events.h"

#include "../var/hmi_language.h"

const lv_font_t * ui_font_ctx_get_font(const ui_font_ctx_t * ctx, uint32_t id)
{
    if(ctx == NULL || ctx->items == NULL) return NULL;
    for(uint32_t i = 0; i < ctx->item_cnt; i++) {
        if(ctx->items[i].id == id) {
            return lv_i18n_get_font_by_key(ctx->items[i].key);
        }
    }
    return NULL;
}

/* ---- 通用: 表格逐单元格字体覆盖回调 (LVGL 8.3: LV_EVENT_DRAW_PART_BEGIN) ----
 * 8.3 的 lv_obj_draw_part_dsc_t 字段:
 *   label_dsc -> 可修改的 label descriptor
 *   part      -> LV_PART_ITEMS 等
 *   id        -> table 已编码为 row * col_cnt + col
 * ctx->id_total = row_cnt * col_cnt, id 直接就是索引。 */
void ui_table_font_draw_task_added_cb(lv_event_t * e)
{
    lv_obj_draw_part_dsc_t * dsc = (lv_obj_draw_part_dsc_t *)lv_event_get_param(e);
    if(dsc == NULL) return;
    if(dsc->part != LV_PART_ITEMS) return;
    if(dsc->label_dsc == NULL) return;

    /* 控件专属信息(映射表/尺寸)由注册参数带回, 不硬编码 -> 可被多个表格复用 */
    const ui_table_font_ctx_t * tctx = (const ui_table_font_ctx_t *)lv_event_get_user_data(e);
    if(tctx == NULL || tctx->col_cnt == 0) return;

    uint32_t id = (uint32_t)dsc->id;         /* 8.3: 已编码 row*col+col */
    if(id >= tctx->ctx.id_total) return;

    const lv_font_t * font = ui_font_ctx_get_font(&tctx->ctx, id);
    if(font == NULL) return;

    dsc->label_dsc->font = font;
}

/* ---- 通用: 按钮矩阵逐按钮字体覆盖回调 (LVGL 8.3: LV_EVENT_DRAW_PART_BEGIN) ----
 * 8.3 的 dsc->id 已是按钮序号(跳过 "\n" 行分隔符), dsc->part=LV_PART_ITEMS。
 * 与表格不同, 按钮先按 [ITEMS] 字体测量文本并居中生成窄框, 换宽字体后框已偏窄,
 * lv_draw_label 会按框宽折行导致汉字竖排, 故需 EXPAND 按新字体重新测量宽度、CENTER 保持居中。 */
void ui_btnmatrix_font_draw_task_added_cb(lv_event_t * e)
{
    lv_obj_draw_part_dsc_t * dsc = (lv_obj_draw_part_dsc_t *)lv_event_get_param(e);
    if(dsc == NULL) return;
    if(dsc->part != LV_PART_ITEMS) return;
    if(dsc->label_dsc == NULL) return;

    /* 控件专属信息(映射表/按钮总数)由注册参数带回 */
    const ui_font_ctx_t * ctx = (const ui_font_ctx_t *)lv_event_get_user_data(e);
    if(ctx == NULL) return;

    uint32_t btn = (uint32_t)dsc->id;        /* 8.3: 按钮序号 */
    if(btn >= ctx->id_total) return;

    const lv_font_t * font = ui_font_ctx_get_font(ctx, btn);
    if(font == NULL) return;

    dsc->label_dsc->font = font;
    dsc->label_dsc->flag |= LV_TEXT_FLAG_EXPAND;
    dsc->label_dsc->align = LV_TEXT_ALIGN_CENTER;
}
