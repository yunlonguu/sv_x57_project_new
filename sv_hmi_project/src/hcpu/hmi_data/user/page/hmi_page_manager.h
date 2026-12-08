#ifndef HMI_PAGE_MANAGER_H
#define HMI_PAGE_MANAGER_H

#include "stdint.h"
#include "stdbool.h"
#include "lvgl.h"
#include "custom/custom.h"      /* HMI_SET_FONT 字体切换宏 */

/* 页面管理器最大页面数 (按实际页面数生成, 最大64) */
#define HMI_PAGE_MAX          6
/* 导航历史栈最大深度 */
#define HMI_NAV_HISTORY_MAX   8

/* 页面创建函数类型: 接收父容器(screen), 在其中创建控件 */
typedef void (*hmi_page_create_fn)(lv_obj_t *parent);
/* 页面销毁函数类型(可选) */
typedef void (*hmi_page_destroy_fn)(void);
/* 页面事件创建/销毁函数类型(可选): 接收父容器(screen), 注册或清理页面级事件 */
typedef void (*hmi_page_event_fn)(lv_obj_t *parent);

/* 页面描述符: 描述一个已注册页面的信息 */
typedef struct {
    const char           *name;       /* 页面名称 */
    hmi_page_create_fn    create;     /* 页面创建函数 */
    hmi_page_destroy_fn   destroy;    /* 页面销毁函数(可为NULL) */
    hmi_page_event_fn     event_create; /* 页面事件创建函数(可为NULL), 加载时调用 */
    hmi_page_event_fn     event_destroy;/* 页面事件销毁函数(可为NULL), 卸载时调用(事件随容器销毁由LVGL自动回收, 此处一般空实现) */
    lv_obj_t             *container;  /* 页面screen对象(lv_obj_create(NULL)) */
    bool                  loaded;     /* 页面是否已加载 */
} hmi_page_desc_t;

/* 导航历史栈: 用于返回上一页 */
typedef struct {
    int  entries[HMI_NAV_HISTORY_MAX]; /* 历史页面索引 */
    int  top;                          /* 栈顶指针 */
} hmi_nav_history_t;

/* 页面管理器: 管理所有页面, 每个页面独立创建为LVGL screen */
typedef struct {
    hmi_page_desc_t   pages[HMI_PAGE_MAX]; /* 已注册页面列表 */
    int               page_count;          /* 已注册页面数量 */
    int               current_page;        /* 当前页面索引(-1表示无) */
    hmi_nav_history_t history;              /* 导航历史栈 */
} hmi_page_mgr_t;

/* 初始化页面管理器 */
void hmi_page_mgr_init(void);
/* 注册页面, 返回页面索引(-1失败) */
int  hmi_page_register(const char *name, hmi_page_create_fn create, hmi_page_destroy_fn destroy, hmi_page_event_fn event_create, hmi_page_event_fn event_destroy);
/* 加载指定页面(创建screen和控件, 不切换显示) */
void hmi_page_load(int page_idx);
/* 显示已加载的页面(激活screen, 无动画) */
void hmi_page_show(int page_idx);
/* 卸载指定页面(销毁screen和控件) */
void hmi_page_unload(int page_idx);
/* 卸载当前页面 */
void hmi_page_unload_current(void);
/* 卸载所有已加载页面, 重置历史栈和当前页面 */
void hmi_page_unload_all(void);
/* 获取当前页面索引 */
int  hmi_page_get_current(void);
/* 导航到指定页面(卸载当前页, 压入历史栈, 加载并显示目标页) */
void hmi_page_navigate_to(int page_idx);
/* 导航到指定页面(带动画): 旧页面container置空后由LVGL自动释放 */
/*   delay     : 动画延迟启动时间(ms) */
/*   clean     : 切换前是否清空旧页面screen内容 */
/*   auto_del  : 动画完成后是否由LVGL自动释放旧screen */
void hmi_page_navigate_to_anim(int page_idx, lv_scr_load_anim_t anim, int duration, int delay, bool clean, bool auto_del);
/* 返回上一页(从历史栈弹出) */
void hmi_page_navigate_back(void);
/* 按名称查找页面索引(-1未找到) */
int  hmi_page_find_by_name(const char *name);
/* 页面是否已加载(容器与控件已创建, 不要求正显示) */
bool hmi_page_is_loaded(int page_idx);
/* 获取页面容器(screen对象): 索引非法或页面未加载(已置空)时返回NULL */
lv_obj_t * hmi_page_get_container(int page_idx);
/* 语言切换: 骨架声明, 业务方可在此实现多语言资源切换 */
void hmi_lang_switch(const char *lang);
/* 主题切换: 骨架声明, 业务方可在此实现主题/配色切换 */
void hmi_theme_switch(const char *theme);

#endif /* HMI_PAGE_MANAGER_H */
