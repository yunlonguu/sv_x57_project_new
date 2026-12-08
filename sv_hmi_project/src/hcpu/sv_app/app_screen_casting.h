/**
 * @file app_screen_casting.h
 * @brief BLE 投屏模块 — 通过 BLE 串行传输接收 JPEG 帧并实时显示
 *
 * 架构：
 *   - 板子作为 BLE Peripheral，手机通过 BLE 串行传输发送 JPEG 帧
 *   - 使用 BLE_SERIAL_TRAN_EXPORT 直接接收数据，不走 watchface 分片
 *   - 3槽缓冲 + FREE/READY/DISPLAYING 状态机，自动丢旧帧
 *   - 内存直解显示（LV_IMG_CF_JPG），不经过文件系统
 *   - 生产消费分离：BLE 回调写 buffer，HMI 主循环取 READY 显示
 *
 * 依赖：
 *   - CONFIG_BLUETOOTH=y (已有)
 *   - CONFIG_BSP_BLE_SERIAL_TRANSMISSION=y (需确认)
 *   - LV_USE_TJPGD=y 或 lvsf_sjpg (已有硬件解码)
 */

#ifndef __APP_SCREEN_CASTING_H__
#define __APP_SCREEN_CASTING_H__

#include "common_typedefs.h"

/* 前向声明 (避免依赖 lvgl.h, 由调用方保证 lv_obj_t 可见) */
struct _lv_obj_t;
typedef struct _lv_obj_t lv_obj_t;

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 初始化 BLE 投屏模块
 * @details 分配 3 槽缓冲区，创建投屏线程，等待 BLE 上电后启动广播
 *           由 sv_user_app.c 中 app_task_init() 调用
 */
void app_screen_casting_init(void);

/**
 * @brief 启动投屏服务（启动 BLE 广播，等待手机连接）
 */
void app_screen_casting_start(void);

/**
 * @brief 停止投屏服务（停止 BLE 广播，清空缓冲槽）
 */
void app_screen_casting_stop(void);

/**
 * @brief 获取投屏当前状态
 * @return SV_TRUE: 正在投屏中, SV_FALSE: 未投屏
 */
sv_uint8_t app_screen_casting_is_active(void);

/**
 * @brief 显示更新 — 消费者接口
 * @details 查找 READY 状态的缓冲槽，通过 LV_IMG_CF_JPG 内存直解显示。
 *           此函数应在 HMI 主循环 (hmi_var_loop) 中周期性调用。
 *           当 is_active 为 SV_FALSE 时直接返回，不做任何操作。
 */
sv_uint8_t sc_display_update(void);

/** 显示模式 */
#define SC_MODE_DASHBOARD   0   /* 仪表模式 (默认) */
#define SC_MODE_CASTING     1   /* 投屏模式 (JPEG 图片) */
#define SC_MODE_NAVI        2   /* 简易导航模式 */

/**
 * @brief 获取当前显示模式
 * @return SC_MODE_DASHBOARD / SC_MODE_CASTING / SC_MODE_NAVI
 */
sv_uint8_t sc_get_display_mode(void);
void sc_set_display_mode(sv_uint8_t mode);
sv_uint8_t sc_need_restore(void);
void sc_clear_restore(void);
void sc_hide_img(void);
void sc_stop_cast(void);
void sc_start_cast(void);
lv_obj_t *sc_get_img(void);

/**
 * @brief 获取简易导航数据 (由 app_screen_navi.c 写入)
 * @param[out] total_dist 总距离 (米)
 * @param[out] total_time 总时间 (秒)
 * @param[out] cur_dist   当前剩余距离 (米)
 * @param[out] cur_time   当前剩余时间 (秒)
 */
void sc_get_navi_data(sv_uint32_t *total_dist, sv_uint32_t *total_time,
                      sv_uint32_t *cur_dist, sv_uint32_t *cur_time);
void sc_get_navi_dest(sv_uint8_t *dest, sv_uint32_t max_len);
void sc_get_navi_cur_name(sv_uint8_t *cur_name, sv_uint32_t max_len);
void sc_get_navi_seg(sv_uint8_t *instruction, sv_uint8_t *road,
                     sv_uint32_t *seg_dist, sv_uint32_t *seg_dur);

#ifdef __cplusplus
}
#endif

#endif /* __APP_SCREEN_CASTING_H__ */
