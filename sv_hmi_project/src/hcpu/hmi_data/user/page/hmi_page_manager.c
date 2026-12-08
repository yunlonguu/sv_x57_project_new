#include "hmi_page_manager.h"
#include "../var/hmi_language.h"
#include <string.h>

/* 全局页面管理器实例 */
static hmi_page_mgr_t g_page_mgr;

/* 初始化页面管理器, 重置状态 */
void hmi_page_mgr_init(void)
{
    memset(&g_page_mgr, 0, sizeof(hmi_page_mgr_t));
    g_page_mgr.current_page = -1;
}

/* 注册页面, 返回页面索引; 页面数已满或create为NULL时返回-1 */
int hmi_page_register(const char *name, hmi_page_create_fn create, hmi_page_destroy_fn destroy, hmi_page_event_fn event_create, hmi_page_event_fn event_destroy)
{
    if (g_page_mgr.page_count >= HMI_PAGE_MAX || create == NULL) return -1;
    int idx = g_page_mgr.page_count++;
    g_page_mgr.pages[idx].name = name;
    g_page_mgr.pages[idx].create = create;
    g_page_mgr.pages[idx].destroy = destroy;
    g_page_mgr.pages[idx].event_create = event_create;
    g_page_mgr.pages[idx].event_destroy = event_destroy;
    g_page_mgr.pages[idx].container = NULL;
    g_page_mgr.pages[idx].loaded = false;
    return idx;
}

/* 加载页面: 创建screen, 调用create函数创建控件(不切换显示) */
void hmi_page_load(int page_idx)
{
    if (page_idx < 0 || page_idx >= g_page_mgr.page_count) return;
    hmi_page_desc_t *p = &g_page_mgr.pages[page_idx];
    if (p->loaded) return;
    p->container = lv_obj_create(NULL); /* 创建为LVGL screen */
    lv_obj_remove_style(p->container, NULL, LV_PART_MAIN | LV_STATE_ANY); /* 仅清 MAIN, 保留滚动条主题样式 */
    p->create(p->container);
    if (p->event_create) p->event_create(p->container); /* 新增: 加载时注册页面事件 */
    p->loaded = true;
}

/* 显示已加载的页面(激活screen, 无动画); 未加载则先加载 */
void hmi_page_show(int page_idx)
{
    if (page_idx < 0 || page_idx >= g_page_mgr.page_count) return;
    hmi_page_desc_t *p = &g_page_mgr.pages[page_idx];
    if (!p->loaded) hmi_page_load(page_idx);
    lv_scr_load(p->container);
}

/* 卸载页面: 调用destroy回调, 删除screen对象 */
void hmi_page_unload(int page_idx)
{
    if (page_idx < 0 || page_idx >= g_page_mgr.page_count) return;
    hmi_page_desc_t *p = &g_page_mgr.pages[page_idx];
    if (!p->loaded) return;
    if (p->destroy) p->destroy();
    if (p->event_destroy) p->event_destroy(p->container); /* 新增: 接口对称, 当前空实现(事件随容器销毁由LVGL自动回收) */
    if (p->container) {
        lv_obj_del(p->container);
        p->container = NULL;
    }
    p->loaded = false;
}

/* 卸载当前页面 */
void hmi_page_unload_current(void)
{
    hmi_page_unload(g_page_mgr.current_page);
}

/* 卸载所有已加载页面, 重置历史栈和当前页面 */
void hmi_page_unload_all(void)
{
    for (int i = 0; i < g_page_mgr.page_count; i++) {
        hmi_page_unload(i);
    }
    g_page_mgr.history.top = 0;
    g_page_mgr.current_page = -1;
}

/* 获取当前页面索引 */
int hmi_page_get_current(void)
{
    return g_page_mgr.current_page;
}

/* 导航到指定页面: 卸载当前页, 压入历史栈, 加载并显示目标页 */
void hmi_page_navigate_to(int page_idx)
{
    if (page_idx < 0 || page_idx >= g_page_mgr.page_count) return;
    if (g_page_mgr.current_page == page_idx) return;
    if (g_page_mgr.current_page >= 0) {
        if (g_page_mgr.history.top < HMI_NAV_HISTORY_MAX) {
            g_page_mgr.history.entries[g_page_mgr.history.top++] = g_page_mgr.current_page;
        }
        hmi_page_unload(g_page_mgr.current_page);
    }
    hmi_page_load(page_idx);
    /* 激活新页面screen */
    lv_scr_load(g_page_mgr.pages[page_idx].container);
    g_page_mgr.current_page = page_idx;
}

/* 导航到指定页面(带动画): 旧页面container置空后由LVGL自动释放 */
/*   delay     : 动画延迟启动时间(ms) */
/*   clean     : 切换前是否清空旧页面screen内容 */
/*   auto_del  : 动画完成后是否由LVGL自动释放旧screen */
void hmi_page_navigate_to_anim(int page_idx, lv_scr_load_anim_t anim, int duration, int delay, bool clean, bool auto_del)
{
    if (page_idx < 0 || page_idx >= g_page_mgr.page_count) return;
    if (g_page_mgr.current_page == page_idx) return;
    int old_page = g_page_mgr.current_page;
    if (old_page >= 0) {
        if (g_page_mgr.history.top < HMI_NAV_HISTORY_MAX) {
            g_page_mgr.history.entries[g_page_mgr.history.top++] = old_page;
        }
        if(auto_del==true)
        {
            hmi_page_desc_t *p_old = &g_page_mgr.pages[old_page];
            /* 先回调event_destroy清空旧页控件句柄集合, 避免旧screen被LVGL自动释放后句柄集合悬空 */
            if (p_old->event_destroy) p_old->event_destroy(p_old->container);
            if(clean)
            {
                /* 切换前清空旧页面screen内容 */
                lv_obj_t * act_scr = lv_scr_act();
                lv_obj_clean(act_scr);
            }
            /* 将旧页面container置空, 由auto_del在动画完成后自动释放 */
            p_old->container = NULL;
            p_old->loaded = false;
        }
    }
    hmi_page_load(page_idx);
    /* 带动画切换, auto_del=true使LVGL在动画后自动释放旧screen */
    lv_scr_load_anim(g_page_mgr.pages[page_idx].container, anim, duration, delay, auto_del);
    g_page_mgr.current_page = page_idx;
}

/* 返回上一页: 从历史栈弹出, 卸载当前页, 加载并显示上一页 */
void hmi_page_navigate_back(void)
{
    if (g_page_mgr.history.top <= 0) return;
    int prev = g_page_mgr.history.entries[--g_page_mgr.history.top];
    if (g_page_mgr.current_page >= 0) {
        hmi_page_unload(g_page_mgr.current_page);
    }
    hmi_page_load(prev);
    /* 激活上一页screen */
    lv_scr_load(g_page_mgr.pages[prev].container);
    g_page_mgr.current_page = prev;
}

/* 按名称查找页面索引 */
int hmi_page_find_by_name(const char *name)
{
    for (int i = 0; i < g_page_mgr.page_count; i++) {
        if (g_page_mgr.pages[i].name && strcmp(g_page_mgr.pages[i].name, name) == 0)
            return i;
    }
    return -1;
}

/* 页面是否已加载: 该页容器与控件是否存在(加载过即成立, 不要求正显示) */
bool hmi_page_is_loaded(int page_idx)
{
    if (page_idx < 0 || page_idx >= g_page_mgr.page_count) return false;
    return g_page_mgr.pages[page_idx].loaded;
}

/* 获取页面容器: 返回指定页面的容器(screen)对象; 索引非法或页面未加载(已置空)时返回NULL */
lv_obj_t * hmi_page_get_container(int page_idx)
{
    if (page_idx < 0 || page_idx >= g_page_mgr.page_count) return NULL;
    return g_page_mgr.pages[page_idx].container;
}

/* 语言切换: 切换 i18n locale 并重建当前页面刷新所有控件文本 */
void hmi_lang_switch(const char *lang)
{
    if (lang == NULL) return;
    lv_i18n_set_locale(lang);
    /* 卸载并重建当前页面, 使 _("") 宏在页面创建时按新 locale 求值 */
    int cur = hmi_page_get_current();
    if (cur >= 0) {
        hmi_page_unload(cur);
        hmi_page_show(cur);
    }
}

/* 主题切换: 骨架实现, 业务方可按需扩展主题支持 */
void hmi_theme_switch(const char *theme)
{
    (void)theme;
    /* TODO: 业务实现, 例如切换主题配色并刷新页面 */
}
