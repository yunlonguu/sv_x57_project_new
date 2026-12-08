/**
 * @file sv_hal_bluetooth.h
 * @brief 蓝牙硬件抽象层接口定义 (SICHE/SF32LB58X)
 * @date 2026-07-07
 */

#ifndef HAL_BLUETOOTH_H
#define HAL_BLUETOOTH_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_bsp_common_cfg.h"
#include "common_typedefs.h"
#include "hal_common_bluetooth.h"
#include "hal_uart.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_HAL_BLUETOOTH        extern

/** @brief 蓝牙HAL逻辑通道号 (当前仅支持单通道) */
#define SV_HAL_BT_CHANNEL              0U

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: HAL 层蓝牙配置结构体 sv_hal_bluetooth_config_t
 *     已上移至 hal_common_bluetooth.h, 本文件不再重复定义。
 *     工作模式统一使用通用层 sv_bt_mode_t (无 HAL 前缀)。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化蓝牙硬件抽象层
 * @param[in] cfg 蓝牙配置参数指针
 * @retval SV_BT_OK           成功
 * @retval SV_BT_ERROR_PARAM  参数错误
 * @retval SV_BT_ERROR        初始化失败
 * @details
 *   - MODULE模式: 初始化对应UART通道, 用于与外部蓝牙模组通信
 *   - CHIP模式:   初始化片上BLE协议栈 (待实现)
 */
EXTERN_SV_HAL_BLUETOOTH sv_bluetooth_err_t hal_bluetooth_init(
    const sv_hal_bluetooth_config_t *cfg);

/**
 * @brief 反初始化蓝牙硬件抽象层
 * @retval SV_BT_OK  成功
 * @retval SV_BT_ERROR_NOT_INIT 未初始化
 * @details
 *   - MODULE模式: 关闭UART通道, 释放资源
 *   - CHIP模式:   反初始化片上BLE协议栈 (待实现)
 */
EXTERN_SV_HAL_BLUETOOTH sv_bluetooth_err_t hal_bluetooth_deinit(void);

/**
 * @brief 写入原始数据到蓝牙硬件
 * @param[in] data 待发送数据指针
 * @param[in] len  数据长度(字节)
 * @return 实际发送字节数, 负数表示失败
 * @note   MODULE模式: 通过UART发送给外部模组
 *         CHIP模式:   通过BLE协议栈发送 (待实现)
 */
EXTERN_SV_HAL_BLUETOOTH sv_int32_t hal_bluetooth_write(
    const sv_uint8_t *data, sv_uint32_t len);

/**
 * @brief 从蓝牙硬件读取原始数据
 * @param[out] data 接收缓冲区指针
 * @param[in]  len  期望读取长度(字节)
 * @return 实际读取字节数, 负数表示失败 (0=暂无数据)
 * @note   MODULE模式: 从UART环形缓冲区读取
 *         CHIP模式:   从BLE协议栈读取 (待实现)
 */
EXTERN_SV_HAL_BLUETOOTH sv_int32_t hal_bluetooth_read(
    sv_uint8_t *data, sv_uint32_t len);

/**
 * @brief 设置HAL层蓝牙事件回调
 * @param callback 事件回调函数指针 (输入, 回调形参类型为 sv_bluetooth_event_data_t*)
 * @note HAL层仅保存该回调指针, 供后续底层事件触发时调用; 传入SV_NULL可清除
 */
EXTERN_SV_HAL_BLUETOOTH void hal_bluetooth_event_callback(
    sv_bluetooth_event_callback_t callback);

/* ======================================================================
 * BLE 数据通道 (HAL 接管: 串行传输服务初始化 + 广播 + 上行接收 + 下行发送)
 *   通道: BLE 串行传输, HAL 接管 cate_id (当前: 0x01 投屏命令 SV_BT_BLE_CATE_DFU),
 *         回调上交的数据带 cate_id, 由上层按业务区分;
 *   流程: BLE 上电 → 注册串行传输 GATT 服务 → 起广播 → 连接/写入 → 回调上交;
 *   数据: 不缓冲, 收到即回调上交(数据指针仅在回调内有效, 需立即消费或拷贝);
 *   开关: 启停是"BLE 上行通道"级别 (广播/连接), 与具体业务无关;
 *         注册与否由 cross-layer 开关 SV_BT_BLE_TAKEOVER_BY_HAL 控制
 * ====================================================================== */

/**
 * @brief 设置BLE上行数据就绪回调 (由上层注册)
 * @param callback 数据回调函数指针 (输入, 形参类型为 sv_bt_ble_data_t*)
 * @note HAL层仅保存该回调指针; 传入SV_NULL可清除已注册回调
 * @note 回调在BLE协议栈上下文中执行: 禁止阻塞/耗时操作/操作LVGL;
 *       数据不缓冲, 回调参数中的 data 指针仅本次回调内有效(需立即消费或拷贝)
 */
EXTERN_SV_HAL_BLUETOOTH void hal_bluetooth_ble_data_callback(
    sv_bt_ble_data_callback_t callback);

/**
 * @brief 启动BLE上行数据通道 (起广播, 等待手机连接)
 * @retval SV_BT_OK 成功 (含"BLE尚未上电": 已登记启动意图, 上电后自动起广播)
 * @note 数据不缓冲: 收到即经 hal_bluetooth_ble_data_callback 上交(回调内消费或拷贝)
 */
EXTERN_SV_HAL_BLUETOOTH sv_bluetooth_err_t hal_bluetooth_ble_start(void);

/**
 * @brief 停止BLE上行数据通道 (停广播 + 状态复位)
 * @retval SV_BT_OK 成功
 * @note 数据不缓冲, 无槽位/缓冲需释放
 */
EXTERN_SV_HAL_BLUETOOTH sv_bluetooth_err_t hal_bluetooth_ble_stop(void);

/**
 * @brief BLE下行发送数据到手机 (串行传输, 超出MTU时由SDK自动分片)
 * @param[in] data 待发送数据指针 (输入, 不可为SV_NULL)
 *                 首字节为 cate_id (业务通道), 其后为业务负载 —— 由调用方自行组装
 * @param[in] len  数据总长度(字节, 含首字节 cate_id, 范围 2 ~ SV_BT_BLE_DATA_MAX_LEN+1)
 * @retval SV_BT_OK:发送成功
 * @retval SV_BT_ERROR_NOT_CONNECTED:当前无BLE连接(直接丢弃, 不缓存)
 * @retval SV_BT_ERROR_PARAM:参数无效(空指针/长度越界)
 * @retval SV_BT_ERROR_SEND_FAILED:协议栈写入失败(发送队列满/内存不足)
 * @note 帧格式由SDK串行传输服务封装: [cate_id(1B)][flag(1B)][len(2B)][data(nB)];
 *       data[0] 仅作为 cate_id 取出, 不进入负载(负载 = data+1, 长度 = len-1)
 * @note !!! 严禁在BLE协议栈回调上下文(事件回调/上行数据回调)中调用 !!!
 *       底层 sibles_write_value() 是"发消息 + 等协议栈回执"的同步调用,
 *       回执由协议栈任务处理; 在协议栈回调里调用 = 等自己返回 = 阻塞
 *       (同 sibles_register_svc_128, 见 hal_bluetooth.c 文件头上下文约束),
 *       请在普通任务上下文调用(UI线程/业务线程)
 * @note 同步等待协议栈回执, 耗时随数据量增长(大帧由SDK逐片等待);
 *       发送队列满时SDK内部最多重试20次, 可能长时间阻塞
 */
EXTERN_SV_HAL_BLUETOOTH sv_bluetooth_err_t hal_bluetooth_ble_send(
    const sv_uint8_t *data, sv_uint32_t len);

#ifdef __cplusplus
}
#endif

#endif /* SV_HAL_BLUETOOTH_H */
