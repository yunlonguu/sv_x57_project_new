/**
 * @file app_wifi_nv.h
 * @brief WiFi 投屏上屏模块 (设备 SoftAP 热点 + TCP Server 收流 → LVGL 全屏显示)
 *
 * 职责:
 *   本模块是独立完整的投屏模块: 初始化时自建 SoftAP 热点 (:2025 TCP Server),
 *   收流线程把数据写入自持双帧槽, HMI(LVGL) 线程取帧上屏:
 *     - JPEG     : LV_IMG_CF_JPG 内存直解全屏显示;
 *     - 其它数据 : 非 JPEG 头直接丢弃并计入统计 (帧协议确认后扩展类型分流)。
 *   app_wifi_ap.c 是另一个独立文件, 本模块不调用它。
 *
 * 分层:
 *   - 本模块 : 只调 SDK 原厂接口 (rt_wlan_* 启动 SoftAP, lwIP BSD socket 收流上屏),
 *              不经过 Server 层, 也不调用项目 BSP/HAL 层函数 (仅引用板级配置宏常量)。
 *
 * 上下文约定:
 *   - app_wifi_nv_init()          : 开机初始化一次 (app_task_init 内调用), 不碰 LVGL;
 *   - app_wifi_nv_display_update(): HMI(LVGL) 线程, 与 sc_display_update() /
 *                                   app_bt_nv_display_update() 放在同一主循环位置;
 *   - app_wifi_nv_reset()         : 任意线程, 只置收起标志, 实际收起在 LVGL 线程执行。
 *
 * 依赖 / 前提:
 *   - 工程需使能 RT_USING_LWIP 与 WiFi (aic8800d40 + SDIO2), 否则本模块初始化失败空转;
 *   - 帧数据在显示期间保持有效, 取到下一帧并完成上屏后才归还上一帧 (LVGL 延迟解码)。
 *
 * @note 帧协议: 当前"一次 recv = 一帧"直通, 待投屏端帧格式确认后按帧头长度切分。
 */

#ifndef __APP_WIFI_NV_H__
#define __APP_WIFI_NV_H__

#include "common_typedefs.h"
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化 WiFi 投屏上屏模块
 * @note 幂等: 重复调用只生效一次;
 * @note 内部完成: SDK rt_wlan 启 SoftAP → 创建 TCP Server (:2025) → 起收流线程;
 *       初始化失败(如未使能 RT_USING_LWIP / WiFi 模组未就绪)时本模块置为不可用;
 * @note 在 app_task_init() 中调用, 不创建/操作任何 LVGL 对象。
 */
void app_wifi_nv_init(void);

/**
 * @brief 设置投屏画面的显示目标 lv_img 控件 (由 NV 界面提供)
 * @param[in] img 外部 lv_img 控件; 传 SV_NULL 恢复模块自建全屏 img
 * @note 必须在 LVGL 线程调用 (通常 NV 页 enter/exit);
 *       外部 img 由调用方持有, 本模块只设置 src/显隐, 不删除它。
 */
void app_wifi_nv_set_img(lv_obj_t *img);

/**
 * @brief 取一帧本模块收流线程收到的数据上屏 (消费者)
 * @return SV_TRUE: 本次完成一次上屏; SV_FALSE: 无新帧 / 模块不可用 / 数据无效
 * @note 必须在 HMI(LVGL) 线程调用 —— 与 sc_display_update() / app_bt_nv_display_update()
 *       放在同一位置, 不要放到网络线程或其它任务里;
 * @note 帧数据在显示期间保持有效; 取到下一帧并完成上屏后才归还上一帧,
 *       以满足 LVGL 延迟解码(绘制时才读 data)的约束。
 */
sv_uint8_t app_wifi_nv_display_update(void);

/**
 * @brief 复位显示状态 (会话结束 / 断开 / 停止投屏时调用)
 * @note 可在任意线程调用: 只置收起标志, 实际收起画面与归还帧槽由
 *       app_wifi_nv_display_update() 在 LVGL 线程执行。
 */
void app_wifi_nv_reset(void);

/**
 * @brief 查询投屏画面是否处于显示状态 (供 HMI 调度层门控主界面刷新)
 * @return SV_TRUE: 当前有投屏帧在显示 (has_frame=1); SV_FALSE: 未显示
 * @note 上屏成功置 1, 会话结束/断链收起后置 0; 可在 LVGL 线程读取。
 */
sv_uint8_t app_wifi_nv_is_active(void);

/**
 * @brief 查询是否有投屏端 TCP 连接 (供状态机提前进入投屏态)
 * @return SV_TRUE: conn_fd>=0 (手机已连上, 即将/正在推流); SV_FALSE: 无连接
 * @note 与 is_active 区别: connected 在第一帧上屏前就为 TRUE, 便于状态机及时切态。
 */
sv_uint8_t app_wifi_nv_is_connected(void);

/**
 * @brief 查询是否有已收完整、待上屏的投屏帧 (供状态机自动跳 NV 界面)
 * @return SV_TRUE: 至少一个帧槽处于 READY; SV_FALSE: 无待上屏帧
 * @note 与 is_connected 区别: connected 只表示 TCP 连上(可能还没数据),
 *       has_pending_frame 表示真正收到一帧完整 JPG, 用它触发跳 NV 更准确。
 *       可在 LVGL 线程读取 (HMI 状态机每拍查询)。
 */
sv_uint8_t app_wifi_nv_has_pending_frame(void);

/**
 * @brief 查询投屏模块当前是否有有效显示目标 img
 * @return SV_TRUE: 有; SV_FALSE: 无(hide 后已清空)
 * @note 供 NV 页自愈: 投屏收起(hide)后 img 被清, 再次投屏前需重新 set_img。
 */
sv_uint8_t app_wifi_nv_has_target(void);

/**
 * @brief 读取运行统计 (调试/诊断)
 * @param[out] frame_get  从收流线程取到的帧数 (任一参数可为 SV_NULL)
 * @param[out] disp_ok    成功上屏帧数
 * @param[out] frame_drop 丢弃帧数 (类型不支持 / 数据无效 / JPEG 头解析失败)
 * @param[out] bytes      累计上屏数据字节数
 */
void app_wifi_nv_get_stat(sv_uint32_t *frame_get, sv_uint32_t *disp_ok,
                          sv_uint32_t *frame_drop, sv_uint32_t *bytes);

#ifdef __cplusplus
}
#endif

#endif /* __APP_WIFI_NV_H__ */
