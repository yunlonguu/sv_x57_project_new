/**
 * @file app_ble_nv.h
 * @brief BLE 投屏数据组装模块 (投屏中间件交来的 CMD 59 数据 → 完整一帧 → 上屏)
 *
 * 职责:
 *   把手机按 CMD 59 分多次发来的画面数据(index 递增, 分片类型标记整包/首/中/尾)
 *   按序拼成一帧完整数据, 再按数据模式交给 LVGL 显示:
 *     - 整屏模式(FULL): 帧是 JPEG            → 全屏图片
 *     - 导航模式(NAV) : 帧是 JSON + 转向图标 → 图标 + 文字
 *
 * 分层 (协议解析与数据组装的边界):
 *   - sv_middleware/sv_cast_screen.c: 内层命令包与 12B 包头字段解析、应答时机、
 *     会话起止事件 —— 本模块只接收解析好的结果(struct sv_cast_screen_pkt_t);
 *   - 本模块: 数据段按序拼接、帧内容分流、LVGL 上屏, 并回报 CMD 50 的 Result。
 *
 * 上下文约定 (重要, 与 HAL 的约束一致):
 *   - app_ble_nv_on_data_pkt()   : 投屏中间件数据回调上下文(= BLE 协议栈)。只解析+拷贝,
 *                                 严禁碰 LVGL、严禁阻塞/耗时操作;
 *   - app_ble_nv_display_update(): HMI(LVGL) 线程上下文。请与 sc_display_update()
 *                                 放在同一调用位置(hmi 主循环), 不要放到 BLE 回调
 *                                 或其它任务里;
 *   - app_ble_nv_init()          : 开机初始化一次(app_ble_init 内调用)。
 *
 * 依据:
 *   - SOL2.0_OTA_18.docx §3.2.22 DFU_FILE_CONTINUAL_PACKET (59 包字段表)
 *   - dox/投屏协议/数据协议流程(1).md §6.1/§6.2 (帧内 10B 业务头与对齐规则)
 *   - ble/ble_pan/ota_app/gui/ota_window.c  (显示侧: ota_handle_nav_info / ota_handle_jpeg_info)
 *   - ble/ble_pan/ota_app/proc/photo_view/ota_photoview_proc.c (模式判定 judge_protocol)
 *
 * 依赖: 仅 RT-Thread + LVGL + 本项目 common_* 头 + 投屏中间件头, 不修改其它模块。
 */

#ifndef __APP_BLE_NV_H__
#define __APP_BLE_NV_H__

#include "common_typedefs.h"
#include "sv_cast_screen.h"     /* sv_cast_screen_pkt_t / SV_CAST_RESULT_* / SV_CAST_PKT_* */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 初始化组装模块 (分配 PSRAM 缓冲 + 互斥锁)
 * @note 幂等: 重复调用只生效一次; 分配失败时置为未初始化, 后续接口全部空转
 * @note 在 app_ble_init() 中调用
 */
void app_ble_nv_init(void);

/**
 * @brief 收到一包 CMD 59 数据 (已由投屏中间件解析出包头字段) 时调用
 * @param[in]  pkt           中间件的解析结果(字段含义见 sv_cast_screen_pkt_t);
 *                           pkt->data 指向本包数据段, 仅本次调用内有效
 * @param[out] out_new_index 漏包重传起点下标(仅返回 SV_CAST_RESULT_LOST 时有效; 可传 SV_NULL)
 * @return CMD 50 的 Result: SV_CAST_RESULT_OK 正常 / _LOST 漏包 / _ERR 错包
 * @note 是否回复 CMD 50 由中间件决定(它看回复位与分片类型), 本模块只回报结果
 * @note 运行在 BLE 协议栈回调上下文: 内部只做解析 + memcpy + 轻量日志(仅前几包)
 */
sv_uint8_t app_ble_nv_on_data_pkt(const sv_cast_screen_pkt_t *pkt,
                                 sv_uint32_t *out_new_index);

/**
 * @brief 取一帧已组装完成的数据上屏 (消费者)
 * @return SV_TRUE: 本次完成一次上屏; SV_FALSE: 无待显示帧
 * @note 必须在 HMI(LVGL) 线程调用 —— 与 sc_display_update() 同一位置
 * @note 模式判定与参考实现一致: 帧首为 FF D8 → 整屏 JPEG; 否则 → 导航模式
 *       (JSON + 转向图标)。数据不符合任何已知格式时只打日志不上屏。
 */
sv_uint8_t app_ble_nv_display_update(void);

/**
 * @brief 复位组装状态 (会话开始/结束 / 断连时调用)
 * @note 只丢弃未完成的组装帧与待显示帧, 保留已分配的缓冲与统计
 * @note 复位会请求收起画面(置标志), 实际收起在 LVGL 线程执行
 */
void app_ble_nv_reset(void);

/**
 * @brief 读取运行统计 (调试/诊断)
 * @param[out] pkt      收到的 CMD 59 包数 (任一参数可为 SV_NULL)
 * @param[out] frame_ok 组装成功帧数
 * @param[out] frame_drop 丢弃帧数
 * @param[out] disp_ok  实际上屏帧数
 * @param[out] bytes    累计数据字节数
 */
void app_ble_nv_get_stat(sv_uint32_t *pkt, sv_uint32_t *frame_ok,
                        sv_uint32_t *frame_drop, sv_uint32_t *disp_ok,
                        sv_uint32_t *bytes);

#ifdef __cplusplus
}
#endif

#endif /* __APP_BLE_NV_H__ */
