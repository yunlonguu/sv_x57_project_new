/**
 * @file sv_server_can.h
 * @brief CAN服务层接口定义
 * @date 2026-04-21
 */

#ifndef SV_SERVER_CAN_H
#define SV_SERVER_CAN_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "sever_common_can.h"


/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_SERVER_CAN            extern

/** @brief Server层接收队列深度(每通道独立, 深度256) */
#define SV_SERVER_CAN_QUEUE_DEPTH       256

/** @brief Server层发送队列深度(每通道独立, 深度128) */
#define SV_SERVER_CAN_TX_QUEUE_DEPTH    512

/** @brief 单通道最大总ID数量(标准+扩展) */
#define SV_SERVER_CAN_MAX_IDS            128

/** @brief HAL层无效通道号(用于标记未配置的物理通道) */
#define SV_HAL_CAN_INVALID_CHANNEL   0xFF

/** @brief CAN轮询任务栈大小(字节) */
#define SV_SERVER_CAN_TASK_STACK_SIZE    4096U

/** @brief CAN轮询任务优先级 */
#define SV_SERVER_CAN_TASK_PRIORITY      1U

/** @brief CAN TX调度任务栈大小(字节) */
#define SV_SERVER_CAN_TX_SCHED_TASK_STACK_SIZE    2048U

/** @brief CAN TX调度任务优先级 */
#define SV_SERVER_CAN_TX_SCHED_TASK_PRIORITY      1U

/** @brief TX调度线程单次最大休眠(ms), 避免空等过久导致新注册/触发项响应滞后 */
#define SV_SERVER_CAN_TX_SCHED_MAX_DELAY_MS       100U

/** @brief 全局"准备发送"挂起缓冲深度(每通道一份, 替代原单帧 tx_pend) */
#define SV_SERVER_CAN_TX_PEND_DEPTH              16U

/** @brief 每通道"按发送ID统计发送失败"的映射表最大条目数 */
#define SV_SERVER_CAN_TX_FAIL_MAP_MAX            64U

/** @brief CAN轮询间隔(ms) */
#define SV_SERVER_CAN_POLL_INTERVAL_MS   1U

/* ---- 内部 TX 发送调度器 (sv_can_tx_sched_*) 配置宏 ---- */
/** @brief 素数表大小与最大注册 ID 数 */
#define SV_CAN_TX_SCHED_PRIME_TABLE_SIZE    128U
#define SV_CAN_TX_SCHED_MAX_IDS             128U
/** @brief 单次 tick 收集输出帧上限(栈上缓冲) */
#define SV_CAN_TX_SCHED_TICK_MAX_OUT        16U

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: Server 层类型 (sv_server_can_default_cfg_t) 已下移至 sever_common_can.h,
 *     本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化CAN通道(BSP初始化 + 创建Server接收队列 + ID缓存)
 * @param cfg     Server层默认配置指针 (输入), 含通道参数(parm)与RX/TX配置表;
 *                通常取自 sv_server_can_get_default_cfg() 并填入本层ID配置表
 * @return sv_int8_t: SV_OK=成功, 其他=失败
 *
 * @note 内部逻辑:
 *       1. 从cfg->parm.channel提取通道号并校验
 *       2. 遍历cfg->rx_config_items, 分类标准帧/扩展帧ID
 *       3. 构建BSP层配置, 调用sv_bsp_can_channel_init完成底层初始化
 *       4. 创建Server层接收/发送队列(深256/512)
 *       5. 缓存ID列表 + 注册TX发送调度表(cfg->tx_config_items)
 */
EXTERN_SV_SERVER_CAN sv_can_err_t sv_server_can_channel_init(const sv_server_can_default_cfg_t *cfg);

/**
 * @brief 反初始化Server(释放队列+BSP资源)
 * @param channel CAN通道号 (输入)
 * @return sv_int8_t: SV_OK=成功
 */
EXTERN_SV_SERVER_CAN sv_can_err_t sv_server_can_deinit(sv_uint8_t channel);

/**
 * @brief 初始化CAN服务层(创建轮询线程)
 * @return SV_CAN_OK:成功, 其他:失败
 * @note 应在任何 sv_server_can_channel_init() 之前调用, 仅需调用一次
 */
EXTERN_SV_SERVER_CAN sv_can_err_t sv_server_can_init(void);

/**
 * @brief 反初始化CAN服务层(删除线程 + 反初始化所有通道)
 * @return SV_CAN_OK:成功, 其他:失败
 */
EXTERN_SV_SERVER_CAN sv_can_err_t sv_server_can_deinit_all(void);

/**
 * @brief 启动所有CAN通道(清空残留队列 + 使能中断)
 * @return sv_int8_t: SV_OK=成功
 */
EXTERN_SV_SERVER_CAN sv_can_err_t sv_server_can_start(void);

/**
 * @brief 停止所有CAN通道(禁用中断 + 清空残留队列)
 * @return sv_int8_t: SV_OK=成功
 */
EXTERN_SV_SERVER_CAN sv_can_err_t sv_server_can_stop(void);

/**
 * @brief 从Server接收队列读取一帧数据(App层调用)
 * @param channel CAN通道号 (输入)
 * @param frame   输出帧缓冲区指针 (输出)
 * @return 本次从队列中读取到的消息数量 (0=队列空, 1=读到1帧)
 *
 * @note 仅需传入通道号和数据缓冲区指针, 内部固定非阻塞读取
 */
EXTERN_SV_SERVER_CAN sv_uint32_t sv_server_can_read_msg(sv_uint8_t channel,
                                                         sv_can_message_t *frame);

/**
 * @brief 发送CAN消息(写入Server TX队列, 异步非阻塞)
 * @param channel CAN通道号 (输入)
 * @param frame   待发送的CAN帧指针 (输入)
 * @return SV_OK:入队成功, SV_ERROR_PARAM:参数错误, SV_ERROR:未初始化/队列入队失败
 *
 * @note 仅将帧写入Server TX队列即返回, 不等待硬件发送完成(异步模式)
 *       队列满时溢出计数++并返回错误, 不阻塞调用者
 */
EXTERN_SV_SERVER_CAN sv_can_err_t sv_server_can_write_msg(sv_uint8_t channel,
                                                       const sv_can_message_t *frame);

/**
 * @brief 反初始化CAN服务层(删除线程 + 反初始化所有通道)
 * @return SV_CAN_OK:成功, 其他:失败
 * @note 已并入 sv_server_can_deinit_all(), 不再单独提供裸轮询接口
 */

/**
 * @brief 清空指定通道的Server队列
 * @param channel CAN通道号 (输入)
 * @return sv_int8_t: SV_OK=成功, 其他=失败
 */
EXTERN_SV_SERVER_CAN sv_can_err_t sv_server_can_clear_queue(sv_uint8_t channel);

/**
 * @brief 获取CAN板载默认配置
 * @param channel CAN通道号
 * @return 默认配置指针（波特率 + CANFD使能 + 工作模式），NULL表示通道号无效
 * @note 从BSP层读取默认值并赋值到Server层结构体，类型完全解耦
 * @warning 返回指向内部static缓冲区的指针, 非线程安全。
 *          调用者应在下次调用前完成数据拷贝, 避免数据被覆盖。
 */
EXTERN_SV_SERVER_CAN const sv_server_can_default_cfg_t *sv_server_can_get_default_cfg(sv_uint8_t channel);

/**
 * @brief 获取发送链路丢帧统计(用于丢帧环节定位)
 * @param channel    CAN通道号 (输入)
 * @param queue_full 输出: App写入时TX队列满导致的丢帧数 (帧未入队, 真实丢帧)
 * @param bsp_busy   输出: 硬件发送邮箱忙累计次数 (非丢帧数)
 * @return SV_CAN_OK:成功, SV_CAN_ERROR_PARAM:参数错误
 *
 * @note 邮箱忙时帧会被暂存为挂起帧、下个周期重发, 不再丢弃。
 *       queue_full 增大=TX队列满导致真实丢帧; bsp_busy 仅反映总线拥塞程度。
 */
EXTERN_SV_SERVER_CAN sv_can_err_t sv_server_can_get_tx_drop_count(sv_uint8_t  channel,
                                                                  sv_uint32_t *queue_full,
                                                                  sv_uint32_t *bsp_busy);

/**
 * @brief 获取指定发送ID的累计发送失败次数(用于统计)
 * @param channel CAN通道号
 * @param can_id  待查询的 CAN 标识符
 * @param count   输出: 该 ID 累计发送失败次数(找不到该 ID 时返回 0)
 * @return SV_CAN_OK=成功, SV_CAN_ERROR_PARAM=通道无效或 count 指针为空
 * @note 失败计数在每次发送尝试失败(队满丢弃 / BSP邮箱忙)时按 can_id 累加,
 *       由内部 sv_can_tx_fail_inc 维护; 每通道最多记录 64 个不同 ID。
 *       调用 sv_server_can_start / sv_server_can_deinit 后会清零。
 */
EXTERN_SV_SERVER_CAN sv_can_err_t sv_server_can_get_tx_fail_count(sv_uint8_t  channel,
                                                                 sv_uint32_t can_id,
                                                                 sv_uint32_t *count);

/**
 * @brief 触发 Server 内部 TX 调度器的事件条目(置 armed=1, 下一 tick 起开始发送)
 * @param channel CAN通道号
 * @param can_id  事件条目的 CAN 标识符
 * @return SV_CAN_OK=成功, SV_CAN_ERROR_CHANNEL=通道无效, SV_CAN_ERROR_PARAM=未找到该 id
 * @note 事件条目需在通道配置的 tx_config_items 中预先以 SV_CAN_TX_TYPE_EVENT 注册。
 *       通常用于 RX 收到某帧后激活对应事件帧的发送。
 */
EXTERN_SV_SERVER_CAN sv_can_err_t sv_server_can_tx_sched_trigger(sv_uint8_t  channel,
                                                                sv_uint32_t can_id);

/**
 * @brief 停止 Server 内部 TX 调度器的事件条目(清 armed=0, 不再参与发送)
 * @param channel CAN通道号
 * @param can_id  事件条目的 CAN 标识符
 * @return SV_CAN_OK=成功, SV_CAN_ERROR_CHANNEL=通道无效, SV_CAN_ERROR_PARAM=未找到该 id
 * @note 与 sv_server_can_tx_sched_trigger 配对使用, 用于 RX 收到停止帧后终止对应事件帧发送。
 */
EXTERN_SV_SERVER_CAN sv_can_err_t sv_server_can_tx_sched_stop(sv_uint8_t  channel,
                                                              sv_uint32_t can_id);

/**
 * @brief 更新 Server 内部 TX 调度器指定条目的发送载荷(不影响发送节奏)
 * @param channel CAN通道号
 * @param can_id  目标条目的 CAN 标识符
 * @param data    新载荷指针(允许 SV_NULL: 仅更新 dlc, 载荷保持不变)
 * @param dlc     新数据长度: 经典CAN帧 0~8, CAN FD帧 0~64
 * @return SV_CAN_OK=成功, SV_CAN_ERROR_CHANNEL=通道无效,
 *         SV_CAN_ERROR_PARAM=参数错误(dlc 超限或未找到该 id)
 * @note 仅覆盖条目的 dlc/data, next_tick/send_count/armed 不变, 发送节奏保持不变;
 *       适用于周期帧载荷动态变化的场景(如实时发送车速/油量等信号值)。
 *       并发保护为"条目级"粒度: 仅"更新的 id"与"发送的 id"相同时才做一致性校验,
 *       不同 id 之间互不阻塞(更新 id1 不影响 id2 的正常发送), 无互斥锁开销;
 *       内部无阻塞型锁, 任务上下文可安全调用。
 *       条目需已通过通道配置的 tx_config_items 注册。
 */
EXTERN_SV_SERVER_CAN sv_can_err_t sv_server_can_tx_sched_update(sv_uint8_t       channel,
                                                                sv_uint32_t      can_id,
                                                                const sv_uint8_t *data,
                                                                sv_uint8_t       dlc);

#ifdef __cplusplus
}
#endif

#endif /* SV_SERVER_CAN_H */
