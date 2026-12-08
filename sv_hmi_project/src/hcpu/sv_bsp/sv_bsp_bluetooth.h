/**
 * @file sv_bsp_bluetooth.h
 * @brief BSP层蓝牙模块接口声明 (引脚→时钟→UART→at_adapter→at_obj→URC注册)
 * @date 2026-06-03
 */

#ifndef SV_BSP_BLUETOOTH_H
#define SV_BSP_BLUETOOTH_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "bsp_common_bluetooth.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_BLUETOOTH extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: BSP 层蓝牙类型 (sv_bsp_bluetooth_default_cfg_t / sv_bsp_bt_pin_item_t /
 *     sv_bsp_bt_pin_map_t) 已上移至 bsp_common_bluetooth.h,
 *     本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 获取蓝牙模块默认配置参数
 * @return 默认配置指针 (只读)
 * @note 数据来源于sv_bsp_bluetooth_cfg.h板级常量表, 无需初始化即可调用
 */
EXTERN_SV_BSP_BLUETOOTH const sv_bsp_bluetooth_default_cfg_t *
    sv_bsp_bluetooth_get_default_cfg(void);

/**
 * @brief BSP层蓝牙模块初始化
 * @param cfg 初始化配置指针 (输入: 由调用者按需组装, 通常以默认配置为基底)
 * @return SV_BT_OK:成功, 其他:失败
 * @note 根据cfg->parm.bt_mode决定初始化路径:
 *       MODULE模式: 模组控制引脚 → UART(通道初始化 + 打开设备) → 第三方协议库
 *       CHIP模式: 暂不初始化UART(预留)
 * @note 板级默认值可由 sv_bsp_bluetooth_get_default_cfg() 获取; 服务层直接下发
 *       自身生效配置即可, 无需在init内部再次获取BSP默认配置
 */
EXTERN_SV_BSP_BLUETOOTH sv_bluetooth_err_t sv_bsp_bluetooth_init(
    const sv_bsp_bluetooth_default_cfg_t *cfg);

/**
 * @brief BSP层蓝牙模块反初始化
 * @return SV_BT_OK:成功
 * @note 逆序清理: 第三方协议库 → UART 设备 → HAL 蓝牙
 *       (仅 MODULE 模式持有协议库与 UART 资源)
 */
EXTERN_SV_BSP_BLUETOOTH sv_bluetooth_err_t sv_bsp_bluetooth_deinit(void);

/**
 * @brief 发送蓝牙命令 (同步发送, 按 bt_mode 与 module_type 分发)
 * @param cmd_cfg 命令配置指针 (输入: cmd_type/params)
 * @return SV_BT_OK:发送成功
 * @return SV_BT_ERROR_NOT_INIT:模块未初始化
 * @return SV_BT_ERROR_PARAM:参数无效(命令配置为空/模式或模组类型不支持)
 * @return SV_BT_ERROR_SEND_FAILED:底层写入失败
 * @note 内部拼帧: [cmd_type(1字节)] [params.data(可选)]
 * @note 分发路径 (依据 init 时保存的配置信息):
 *       MODULE 模式 → 第三方协议库 (如 sv_bt936e_lib_write, 经 UART 下发)
 *       CHIP   模式 → hal_bluetooth_write() (直接驱动 BT 协议栈)
 * @note 超时/重试由上层AT引擎管理, BSP层不做重试
 */
EXTERN_SV_BSP_BLUETOOTH sv_bluetooth_err_t sv_bsp_bluetooth_send_cmd(
    const sv_bluetooth_cmd_cfg_t *cmd_cfg);

/**
 * @brief BSP层读取蓝牙原始数据 (非阻塞, 按 bt_mode 与 module_type 分发)
 * @param[out] data 接收缓冲区指针
 * @param[in]  len  期望读取长度(字节)
 * @return 实际读取字节数, 0=暂无数据, 负数表示失败 (SV_BT_ERROR_*)
 * @note 分发路径 (与 send_cmd 对称, 同一链路收发一致):
 *       MODULE 模式 → 第三方协议库 (如 sv_bt936e_lib_read,
 *                     经 UART 环形缓冲区读取)
 *       CHIP   模式 → hal_bluetooth_read() (事件亦可由 HAL 回调上送)
 * @note 未初始化返回 SV_BT_ERROR_NOT_INIT; 参数非法返回 SV_BT_ERROR_PARAM
 * @note 应由Server层poll函数周期性调用, 建议间隔5~10ms
 */
EXTERN_SV_BSP_BLUETOOTH sv_int32_t sv_bsp_bluetooth_read(
    sv_uint8_t *data, sv_uint32_t len);

/**
 * @brief 设置BSP层蓝牙事件回调
 * @param callback 事件回调函数指针 (输入, 回调形参类型为 sv_bluetooth_event_data_t*)
 * @note 由上层(server)注册; BSP不持有回调, 直接透传到HAL层
 *       传入SV_NULL可清除已注册的回调
 */
EXTERN_SV_BSP_BLUETOOTH void sv_bsp_bluetooth_event_callback(
    sv_bluetooth_event_callback_t callback);

/* ======================================================================
 * BLE 数据通道 (上行接收 + 下行发送)
 *   本层不持有任何状态, 全部接口直接透传到 HAL 层;
 *   数据含 cate_id (业务通道), 由上层按业务区分
 * ====================================================================== */

/**
 * @brief 设置BSP层BLE上行数据就绪回调 (整帧上交)
 * @param callback 数据回调函数指针 (输入, 形参类型为 sv_bt_ble_data_t*)
 * @note 由上层(Server)注册; BSP不持有回调, 直接透传到HAL层
 *       传入SV_NULL可清除已注册的回调
 * @note 回调在BLE协议栈上下文中执行, 回调内不应做耗时操作或调用阻塞接口
 */
EXTERN_SV_BSP_BLUETOOTH void sv_bsp_bluetooth_ble_data_callback(
    sv_bt_ble_data_callback_t callback);

/**
 * @brief 启动BLE上行数据通道 (透传HAL)
 * @return SV_BT_OK:成功, SV_BT_ERROR_NOT_SUPPORT:未支持(预留)
 */
EXTERN_SV_BSP_BLUETOOTH sv_bluetooth_err_t sv_bsp_bluetooth_ble_start(void);

/**
 * @brief 停止BLE上行数据通道 (透传HAL)
 * @return SV_BT_OK:成功, 其他:失败(HAL返回值)
 */
EXTERN_SV_BSP_BLUETOOTH sv_bluetooth_err_t sv_bsp_bluetooth_ble_stop(void);

/**
 * @brief BLE下行发送数据到手机 (透传HAL)
 * @param[in] data 待发送数据指针 (输入, 不可为SV_NULL)
 *                 首字节为 cate_id (业务通道), 其后为业务负载, 由调用方自行组装
 * @param[in] len  数据总长度(字节, 含首字节 cate_id, 范围 2 ~ SV_BT_BLE_DATA_MAX_LEN+1)
 * @return SV_BT_OK:成功, 其他:HAL返回值
 * @return SV_BT_ERROR_NOT_CONNECTED:BLE未连接
 * @return SV_BT_ERROR_PARAM:参数无效
 * @return SV_BT_ERROR_SEND_FAILED:协议栈写入失败
 * @note 本层不持有状态, 直接透传到HAL层
 * @note 回调/阻塞约束见 hal_bluetooth_ble_send() 说明
 */
EXTERN_SV_BSP_BLUETOOTH sv_bluetooth_err_t sv_bsp_bluetooth_ble_send(
    const sv_uint8_t *data, sv_uint32_t len);

#ifdef __cplusplus
}
#endif

#endif /* SV_BSP_BLUETOOTH_H */
