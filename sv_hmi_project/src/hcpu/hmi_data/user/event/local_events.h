#ifndef EVENT_LOCAL_EVENTS_H
#define EVENT_LOCAL_EVENTS_H

#include "lvgl.h"

/* 逐格/逐按钮多语言字体覆盖上下文 (LVGL 8.3: LV_EVENT_DRAW_PART_BEGIN 使用) */

/* 单元格 / 按钮 多语言键值映射项 (id -> 多语言 key)
 * table:    id = row * col_cnt + col
 * btnmatrix: id = 按钮序号(跳过 "\n" 行分隔符) */
typedef struct {
    uint32_t     id;
    const char * key;
} ui_key_map_item_t;

/* 单个控件的字体覆盖上下文: 作为 user_data 随事件注册, 用于区分"哪个控件" */
typedef struct {
    const ui_key_map_item_t * items;     /* 本控件"id -> 多语言 key"映射表 */
    uint32_t                   item_cnt; /* 映射表项数 */
    uint32_t                   id_total; /* 本控件索引总数(越界保护): table = row*col, btnmatrix = 按钮数 */
} ui_font_ctx_t;

/* 表格字体覆盖上下文: 在通用上下文基础上附带列数, 用于把 (row, col) 折成一维 id */
typedef struct {
    ui_font_ctx_t ctx;
    uint32_t      col_cnt;   /* 列数 */
} ui_table_font_ctx_t;

/* 取"多语言字体": 命中映射表返回该词条字体, 未命中返回 NULL */
const lv_font_t * ui_font_ctx_get_font(const ui_font_ctx_t * ctx, uint32_t id);

/* 通用: 表格逐单元格字体覆盖回调 (需控件已添加 LV_OBJ_FLAG_SEND_DRAW_TASK_EVENTS)
 * 注册时 user_data 传 ui_table_font_ctx_t 指针 */
void ui_table_font_draw_task_added_cb(lv_event_t * e);

/* 通用: 按钮矩阵逐按钮字体覆盖回调 (需控件已添加 LV_OBJ_FLAG_SEND_DRAW_TASK_EVENTS)
 * 注册时 user_data 传 ui_font_ctx_t 指针 */
void ui_btnmatrix_font_draw_task_added_cb(lv_event_t * e);

#endif /* EVENT_LOCAL_EVENTS_H */
