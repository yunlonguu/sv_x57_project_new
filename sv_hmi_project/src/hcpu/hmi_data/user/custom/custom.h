/**
 * @file custom.h
 * @brief 用户业务总入口：集中 init + 6 态界面状态机
 *
 * 分层：
 *   hmi_var_init()  → custom_init()   集中初始化 custom/ 下所有模块
 *   hmi_var_loop()  → custom_loop()   唯一的界面状态机
 *
 * 6 个 page 模块 (独立文件 + struct 封装变量):
 *   ANIM / ONE_POINT / TWO_POINT / NV / QRCODE / OTA
 * 切换来源: 按键事件 或 手机 App 投屏事件, 都通过 custom_set_page() 请求。
 */
#ifndef CUSTOM_H
#define CUSTOM_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "lvgl.h"
#include "lvsf_font.h"          /* lv_ext_lable_set_fixed_font */

/* ============================================================
 * 字体切换开关 + 统一设置宏 (page/ 下界面统一使用)
 *   1 = 点阵字体 (HMI_SET_FONT 使用 bmp 位图字体指针)
 *   0 = 矢量字库 (HMI_SET_FONT 使用 lv_ext_lable_set_fixed_font)
 * ============================================================ */
#define HMI_DEV_FONT_BITMAP     0

#if HMI_DEV_FONT_BITMAP
#define HMI_SET_FONT(obj, bmp, name, size) \
    lv_obj_set_style_text_font((obj), (bmp), LV_PART_MAIN | LV_STATE_DEFAULT)
#else
#define HMI_SET_FONT(obj, bmp, name, size) \
    lv_ext_lable_set_fixed_font((obj), (size), lv_color_hex(0xffffff), (name))
#endif

/* ============================================================
 * 界面 page 状态 (6 态)
 * ============================================================ */
typedef enum {
    CUSTOM_PAGE_ANIM = 0,       /* 开机动画       */
    CUSTOM_PAGE_ONE_POINT,      /* 单指针界面     */
    CUSTOM_PAGE_TWO_POINT,      /* 双指针界面     */
    CUSTOM_PAGE_NV,             /* 导航投屏界面   */
    CUSTOM_PAGE_QRCODE,         /* 二维码界面     */
    CUSTOM_PAGE_OTA,            /* OTA 界面       */
    CUSTOM_PAGE_MAX,
} custom_page_t;

/** @brief 集中初始化 custom/ 下所有业务模块 */
void custom_init(void);

/** @brief 界面状态机调度 (LVGL 线程每拍调用) */
void custom_loop(uint32_t delta_ms);

/**
 * @brief 请求切换界面 (按键/手机事件触发都走这里)
 * @param[in] page 目标界面
 * @note 实际切换在下一拍 custom_loop() 执行, 避免在中断/回调上下文碰 LVGL。
 */
void custom_set_page(custom_page_t page);

/** @brief 查询当前界面 */
custom_page_t custom_get_page(void);

/**
 * @brief 按固定顺序轮询切换到下一界面 (触摸 mai_car / 长按上键 共用)
 * @note 顺序: 双指针→单指针→导航→升级→二维码→双指针...;
 *       当前不在表中(如动画页)则从双指针开始。
 */
void custom_page_cycle_next(void);

#ifdef __cplusplus
}
#endif

#endif /* CUSTOM_H */
