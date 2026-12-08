/**
 * @file sv_server_bluetooth.h
 * @brief 蓝牙服务层接口声明 (命令转发 + 周期轮询 + 事件回调分发)
 * @date 2026-06-03
 */

#ifndef SV_SERVER_BLUETOOTH_H
#define SV_SERVER_BLUETOOTH_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "sever_common_bluetooth.h"

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: Server 层蓝牙配置结构体 sv_server_bluetooth_default_cfg_t
 *     已下移至 sever_common_bluetooth.h, 本文件不再重复定义。
 *     处理模式统一使用通用层 sv_bt_mode_t (无 Server 前缀)。 */

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_SERVER_BLUETOOTH          extern

/** @brief 服务层蓝牙任务栈大小(字节) */
#define SV_SERVER_BT_TASK_STACK_SIZE        4096U

/** @brief 服务层蓝牙任务优先级 */
#define SV_SERVER_BT_TASK_PRIORITY          3U

/** @brief AT引擎轮询间隔(ms) */
#define SV_SERVER_BT_POLL_INTERVAL_MS       5U

/** @brief 命令表未命中该命令时的默认超时(ms) */
#define SV_SERVER_BT_CMD_DEFAULT_TIMEOUT_MS 3000U

/** @brief 命令表未命中该命令时的默认"支持打断"取值 (0=忙碌时不允许下发, 保守策略) */
#define SV_SERVER_BT_CMD_DEFAULT_ALLOW_BUSY 0U

/** @brief 等待槽空值 (等待中的命令 >= SV_BT_CMD_MAX 表示当前无等待) */
#define SV_SERVER_BT_WAIT_CMD_NONE          ((sv_bluetooth_cmd_type_t)SV_BT_CMD_MAX)

/** @brief 命令参数 hex 打印的最大字节数 (超出部分仅以 "..." 提示, 防止日志过长) */
#define SV_SERVER_BT_LOG_DUMP_MAX_LEN   32U

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 获取蓝牙模块默认配置
 * @return 默认配置指针, NULL表示获取失败
 * @note 从BSP层读取默认值并赋值到Server层结构体, 类型完全解耦
 * @note 同时填入Server层算法配置默认值: 命令超时表指向Server内部默认超时表
 */
EXTERN_SV_SERVER_BLUETOOTH const sv_server_bluetooth_default_cfg_t *
    sv_server_bluetooth_get_default_cfg(void);

/**
 * @brief 服务层蓝牙模块初始化 (调BSP init + 创建任务)
 * @param cfg 蓝牙配置指针 (输入, 可由get_default_cfg获取)
 *            命令表可选: cfg->cmd_timeout_map 为空(或 cmd_timeout_count 为 0)时使用
 *            Server内部默认命令表; 自定义表须按"直接寻址"组织
 *            (下标=命令枚举值, 长度 >= SV_BT_CMD_MAX, 槽位无效判据 timeout_ms==0)
 * @return SV_BT_OK:成功, 其他:失败
 */
EXTERN_SV_SERVER_BLUETOOTH sv_bluetooth_err_t sv_server_bluetooth_init(
    const sv_server_bluetooth_default_cfg_t *cfg);

/**
 * @brief 服务层蓝牙模块反初始化
 * @return SV_BT_OK:成功
 * @note 停止任务→释放Server层资源→调用BSP反初始化
 */
EXTERN_SV_SERVER_BLUETOOTH sv_bluetooth_err_t sv_server_bluetooth_deinit(void);

/**
 * @brief 发送蓝牙命令 (非阻塞, 透传到BSP层)
 * @param cmd_cfg 命令配置指针 (输入: cmd_type + 对应参数)
 * @return SV_BT_OK:下发成功并进入忙碌态 (执行结果由事件异步通知)
 * @return SV_BT_ERROR_BUSY:服务忙(有未完成命令)且该命令"不支持打断", 拒绝下发
 * @return SV_BT_ERROR_NOT_INIT:模块未初始化
 * @return SV_BT_ERROR_PARAM:参数无效
 * @note
 *   - 用户只需填写cmd_type和对应的params
 *   - 超时时间与"支持打断"由Server层命令表决定, 用户无需关心
 *   - 忙碌态下仅"支持打断=1"的命令可下发: 旧命令按被抢占结束, 新命令接管
 *   - 忙碌态且命令"不支持打断"时: 直接返回 SV_BT_ERROR_BUSY, 不产生任何事件
 *     (调用方必须自行检查返回值)
 *   - 命令执行结果通过SV_BT_EVENT_CMD_DONE事件回调异步通知
 */
EXTERN_SV_SERVER_BLUETOOTH sv_bluetooth_err_t sv_server_bluetooth_send_cmd(
    const sv_bluetooth_cmd_cfg_t *cmd_cfg);

/**
 * @brief 检查服务层蓝牙模块是否已初始化
 * @return SV_TRUE:已初始化, SV_FALSE:未初始化
 */
EXTERN_SV_SERVER_BLUETOOTH sv_bool_t sv_server_bluetooth_check_state(void);

/* 注: 事件队列读取接口 sv_server_bluetooth_read_msg() 已删除 ——
 *     事件改为在 sv_server_bluetooth_init() 时通过 cfg->event_cb 注册的回调直接上报。 */

/* ======================================================================
 * BLE 数据通道 (上行接收 + 下行发送)
 *   链路: HAL(收完整帧) → BSP(纯透传) → Server(本层回调分发)
 *         → App/HMI(按 cate_id 区分业务, LVGL 相关留在 App 侧)
 *   取数据: 只走"注册数据回调(推送)"一条路径 —— HAL/Server 均不缓冲,
 *           数据在回调内即消费; 原 ble_get_data 轮询(拉取) + release 归还
 *           已删除(HAL 侧本就无槽, 空实现)
 * ====================================================================== */

/**
 * @brief 注册BLE上行数据就绪回调 (整帧推送)
 * @param cb 数据回调函数指针 (输入, 传SV_NULL可注销)
 * @return SV_BT_OK:成功
 * @return SV_BT_ERROR_NOT_INIT:模块未初始化
 * @note 回调在BLE协议栈上下文中执行: 禁止阻塞、禁止耗时操作、禁止操作LVGL;
 *       数据不缓冲: data 指向的数据仅在本次回调内有效(回调返回后即失效),
 *       需要长期保存须在回调内自行拷贝;
 *       回调内按 data->cate_id 区分业务
 * @note 未注册回调时到达的数据直接丢弃(HAL 不缓冲, 无槽位可归还)
 */
EXTERN_SV_SERVER_BLUETOOTH sv_bluetooth_err_t sv_server_bluetooth_ble_reg_data_cb(
    sv_bt_ble_data_callback_t cb);

/**
 * @brief 启动BLE上行数据通道 (使能广播, 等待手机连接)
 * @return SV_BT_OK:成功 (结果由数据回调/状态查询体现)
 * @return SV_BT_ERROR_NOT_INIT:模块未初始化
 * @return SV_BT_ERROR_PARAM:当前承载形态不支持(仅内置协议栈CHIP形态支持)
 * @return SV_BT_ERROR_NOT_SUPPORT:未支持(外挂AT模组形态无该能力)
 */
EXTERN_SV_SERVER_BLUETOOTH sv_bluetooth_err_t sv_server_bluetooth_ble_start(void);

/**
 * @brief 停止BLE上行数据通道 (停止广播 / 断开连接 / 状态复位)
 * @return SV_BT_OK:成功
 * @return SV_BT_ERROR_NOT_INIT:模块未初始化
 */
EXTERN_SV_SERVER_BLUETOOTH sv_bluetooth_err_t sv_server_bluetooth_ble_stop(void);

/**
 * @brief BLE下行发送数据到手机 (透传BSP/HAL)
 * @param[in] data 待发送数据指针 (输入, 不可为SV_NULL)
 *                 首字节为 cate_id (业务通道), 其后为业务负载, 由调用方自行组装
 * @param[in] len  数据总长度(字节, 含首字节 cate_id, 范围 2 ~ SV_BT_BLE_DATA_MAX_LEN+1)
 * @return SV_BT_OK:成功 (已交给协议栈, 送达结果无回调)
 * @return SV_BT_ERROR_NOT_INIT:模块未初始化
 * @return SV_BT_ERROR_PARAM:参数无效 / 当前承载形态不支持(仅内置协议栈CHIP形态)
 * @return SV_BT_ERROR_NOT_CONNECTED:BLE未连接
 * @return SV_BT_ERROR_SEND_FAILED:协议栈写入失败
 * @note 本层不缓存数据, 未连接时直接返回失败, 是否重发由调用方决定
 * @note 阻塞约束: 禁止在BLE协议栈回调上下文中调用, 详见 hal_bluetooth_ble_send()
 */
EXTERN_SV_SERVER_BLUETOOTH sv_bluetooth_err_t sv_server_bluetooth_ble_send(
    const sv_uint8_t *data, sv_uint32_t len);

#ifdef __cplusplus
}
#endif

#endif /* SV_SERVER_BLUETOOTH_H */
