/* hmi_language.h - 多语言词条与运行时切换接口 (自动生成) */
#ifndef HMI_LANGUAGE_H
#define HMI_LANGUAGE_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

/* 词条索引 */
enum {
    LV_I18N_IDX_key_placeholder = 0,
    LV_I18N_IDX_S = 1
};

/* 单个状态下的字体配置 (运行时由 lv_i18n_font_apply_vector/lv_i18n_font_apply_bin 注入) */
typedef struct {
    lv_state_t state;            /* 生效状态: LV_STATE_DEFAULT / LV_STATE_PRESSED / ... */
    const char * state_name;     /* 状态名字符串, 便于调试与按名查找 */
    const lv_font_t * font_name; /* 该状态使用的字体, NULL 表示未加载/未配置 */
    uint16_t font_size;          /* 该状态字号 */
} lv_i18n_font_t;

typedef struct {
    const char * text;
    const lv_font_t * font_name; /* DEFAULT 状态字体, 与 fonts[0] 保持一致, 供单次取值使用 */
    uint16_t font_size;          /* DEFAULT 状态字号 */
    const lv_i18n_font_t * fonts;    /* 多状态字体数组, NULL 表示该词条只有 DEFAULT */
    uint16_t font_count;             /* fonts 数组长度, 无多状态时为 0 */
} lv_i18n_entry_t;

typedef struct {
    const char * lang_name;
    const lv_i18n_entry_t * entries;
    const uint16_t * plural_fn;
} lv_i18n_lang_t;

extern const lv_i18n_lang_t * language_p;
extern const lv_i18n_lang_t m_languages[];

const lv_font_t * lv_i18n_get_font_by_idx(uint32_t idx);
const lv_font_t * lv_i18n_get_font_by_key(const char * key);
const lv_font_t * lv_i18n_get_font_by_idx_state(uint32_t idx, lv_state_t state);
uint16_t lv_i18n_get_font_size_by_idx(uint32_t idx, lv_state_t state);
/* 把词条的全状态字体一次性套用到控件上 (多状态字体落在控件本身, 子 label 经可继承属性自动生效) */
void lv_i18n_apply_font_all_states(lv_obj_t * obj, uint32_t idx, lv_part_t part);
void lv_i18n_set_locale(const char * locale);
const char * lv_i18n_get_locale(void);
void lv_i18n_init(void);
void lv_i18n_font_apply_vector(void);
void lv_i18n_font_apply_bin(void);
const char * lv_i18n_get_text(const char * key);
const char * lv_i18n_n_get_text(const char * key, int num);
#define _(str) lv_i18n_get_text(str)
#define _p(str, num) lv_i18n_n_get_text(str, num)
#define LV_I18N_APPLY_FONT(obj, key, part) do { \
    lv_i18n_apply_font_all_states((obj), LV_I18N_IDX_##key, (part)); \
} while (0)

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif
#ifdef __cplusplus
}
#endif
#endif /* HMI_LANGUAGE_H */
