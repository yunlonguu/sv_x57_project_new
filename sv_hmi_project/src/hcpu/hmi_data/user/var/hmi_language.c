/* hmi_language.c - 多语言词条数据 (自动生成) */
#include "hmi_language.h"
#include <string.h>

/* 运行时文本查找 (按 key 字符串匹配 singular_idx) */
static const char * singular_idx[] = {
    "key_placeholder",
};

const char * lv_i18n_get_text(const char * key) {
    if (language_p == NULL || key == NULL) return key;
    for (int i = 0; i < LV_I18N_IDX_S; i++) {
        if (strcmp(singular_idx[i], key) == 0) return language_p->entries[i].text;
    }
    return key;
}

const char * lv_i18n_n_get_text(const char * key, int num) {
    (void)num;
    return lv_i18n_get_text(key);
}

const lv_i18n_lang_t * language_p = NULL;

static lv_i18n_entry_t m_language_language1_entries[] = {
    [LV_I18N_IDX_key_placeholder] = { .text = "key_placeholder", .font_name = NULL, .font_size = 14 },
};

const lv_i18n_lang_t m_language_language1 = {
    .lang_name = "language_1",
    .entries = m_language_language1_entries,
    .plural_fn = NULL,
};

const lv_i18n_lang_t m_languages[] = {
    m_language_language1,
};

const char * lv_i18n_get_locale(void) {
    return language_p ? language_p->lang_name : NULL;
}

void lv_i18n_set_locale(const char * locale) {
    if (locale == NULL) return;
    for (int i = 0; i < (int)(sizeof(m_languages)/sizeof(m_languages[0])); i++) {
        if (strcmp(m_languages[i].lang_name, locale) == 0) {
            language_p = &m_languages[i];
            lv_i18n_font_apply_vector();
            lv_i18n_font_apply_bin();
            return;
        }
    }
}

void lv_i18n_init(void) {
    if (language_p == NULL && (sizeof(m_languages)/sizeof(m_languages[0])) > 0)
        language_p = &m_languages[0];   /* 初始语言: currentLanguage -> language_1 */
    lv_i18n_font_apply_vector();
    lv_i18n_font_apply_bin();
}

void lv_i18n_font_apply_vector(void) {
    /* 多状态词条: 注入各状态字体, 并把 DEFAULT 同步回 entry.font_name */
}

void lv_i18n_font_apply_bin(void) {
}

const lv_font_t * lv_i18n_get_font_by_idx(uint32_t idx) {
    if (language_p == NULL || idx >= LV_I18N_IDX_S) return NULL;
    return language_p->entries[idx].font_name;
}

const lv_font_t * lv_i18n_get_font_by_key(const char * key) {
    if (language_p == NULL || key == NULL) return NULL;
    for (int i = 0; i < LV_I18N_IDX_S; i++) {
        if (strcmp(singular_idx[i], key) == 0) return language_p->entries[i].font_name;
    }
    return NULL;
}

/* 词条字体查找: 精确状态 -> LV_STATE_DEFAULT -> NULL */
static const lv_i18n_font_t * lv_i18n_find_font(const lv_i18n_entry_t * entry, lv_state_t state) {
    if (entry == NULL || entry->fonts == NULL || entry->font_count == 0) return NULL;
    for (uint16_t i = 0; i < entry->font_count; i++) {
        if (entry->fonts[i].font_name != NULL && entry->fonts[i].state == state) return &entry->fonts[i];
    }
    for (uint16_t i = 0; i < entry->font_count; i++) {
        if (entry->fonts[i].font_name != NULL && entry->fonts[i].state == LV_STATE_DEFAULT) return &entry->fonts[i];
    }
    return NULL;
}

const lv_font_t * lv_i18n_get_font_by_idx_state(uint32_t idx, lv_state_t state) {
    if (language_p == NULL || idx >= LV_I18N_IDX_S) return NULL;
    const lv_i18n_entry_t * entry = &language_p->entries[idx];
    if (entry->fonts == NULL) return (state == LV_STATE_DEFAULT) ? entry->font_name : NULL;
    const lv_i18n_font_t * f = lv_i18n_find_font(entry, state);
    return f ? f->font_name : ((state == LV_STATE_DEFAULT) ? entry->font_name : NULL);
}

uint16_t lv_i18n_get_font_size_by_idx(uint32_t idx, lv_state_t state) {
    if (language_p == NULL || idx >= LV_I18N_IDX_S) return 0;
    const lv_i18n_entry_t * entry = &language_p->entries[idx];
    if (entry->fonts == NULL) return (state == LV_STATE_DEFAULT) ? entry->font_size : 0;
    const lv_i18n_font_t * f = lv_i18n_find_font(entry, state);
    return f ? f->font_size : ((state == LV_STATE_DEFAULT) ? entry->font_size : 0);
}

/* 把词条的全部状态字体一次性套用到控件上: 多状态字体落在控件本身, 内部 label 靠可继承属性生效 */
void lv_i18n_apply_font_all_states(lv_obj_t * obj, uint32_t idx, lv_part_t part) {
    if (obj == NULL || language_p == NULL || idx >= LV_I18N_IDX_S) return;
    const lv_i18n_entry_t * entry = &language_p->entries[idx];
    if (entry->fonts != NULL) {
        for (uint16_t i = 0; i < entry->font_count; i++) {
            if (entry->fonts[i].font_name == NULL) continue;
            lv_obj_set_style_text_font(obj, entry->fonts[i].font_name, part | entry->fonts[i].state);
        }
        return;
    }
    if (entry->font_name != NULL) lv_obj_set_style_text_font(obj, entry->font_name, part | LV_STATE_DEFAULT);
}
