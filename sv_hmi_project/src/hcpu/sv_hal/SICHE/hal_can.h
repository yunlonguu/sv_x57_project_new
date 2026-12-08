/**
 * @file hal_can.h
 * @brief CAN硬件抽象层接口定义
 * @date 2026-04-21
 */

#ifndef HAL_CAN_H
#define HAL_CAN_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 + 平台相关类型定义
 * ====================================================================== */
#include "sv_bsp_common_cfg.h"
#include "common_typedefs.h"
#include "hal_common_can.h"
#include "register.h"
#include "sv_os.h"            /* sv_sem_t (非裸机后端) */

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_HAL_CAN        extern
#define SV_HAL_CAN_SAMPLEPOINT_MIN (750U)
#define SV_HAL_CAN_SAMPLEPOINT_MAX (875U)

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: HAL 层类型 (sv_hal_can_channel_t / sv_hal_can_resource_t / sv_hal_can_config_t)
 *     已上移至 hal_common_can.h, 本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化CAN模块
 * @retval SV_CAN_OK 成功
 * @details 复位模块内部软件状态(各通道RX环形缓冲控制字段), 应在通道初始化前调用一次;
 *          CAN 时钟/外设配置在通道初始化时按需完成
 */
EXTERN_SV_HAL_CAN sv_can_err_t hal_can_init(void);

/**
 * @brief 配置并使能单个CAN通道(时钟+MCAN滤波器+启动)
 * @param cfg CAN通道配置指针 (输入)
 * @retval SV_CAN_OK:成功, 其他:失败
 */
EXTERN_SV_HAL_CAN sv_can_err_t hal_can_channel_init(sv_hal_can_config_t *cfg);

/**
 * @brief 反初始化CAN外设
 * @param physical_channel 物理通道号 (输入)
 * @return sv_int8_t: 0=成功, 其他=失败
 */
EXTERN_SV_HAL_CAN sv_can_err_t hal_can_deinit(sv_hal_can_channel_t physical_channel);

/**
 * @brief 启动CAN通道 (使能中断 + 启动收发)
 * @param physical_channel 物理通道号 (输入)
 * @return sv_int8_t: 0=成功, SV_CAN_ERROR_CHANNEL=无效通道
 */
EXTERN_SV_HAL_CAN sv_can_err_t hal_can_start(sv_hal_can_channel_t physical_channel);

/**
 * @brief 停止CAN通道 (禁能中断 + 停止收发)
 * @param physical_channel 物理通道号 (输入)
 * @return sv_int8_t: 0=成功, SV_CAN_ERROR_CHANNEL=无效通道
 */
EXTERN_SV_HAL_CAN sv_int8_t hal_can_stop(sv_hal_can_channel_t physical_channel);

/**
 * @brief 发送CAN消息(写入MCAN硬件TX FIFO)
 * @param physical_channel 物理通道号 (输入)
 * @param frame            待发送的CAN帧指针 (输入)
 * @return SV_OK:成功, SV_ERROR_BUSY:TX FIFO忙, 其他:失败
 *
 * @note 内部流程:
 *       1. 检查MCAN TX FIFO可用空间(3个邮箱)
 *       2. 帧格式转换(sv_can_message_t → mcan_tx_buffer_t)
 *       3. 写入MCAN TX FIFO后硬件自动发送
 */
EXTERN_SV_HAL_CAN sv_int8_t hal_can_write_msg(sv_hal_can_channel_t physical_channel,
                                                 const sv_can_message_t *frame);

/**
 * @brief 从软件RX环形缓冲读取一帧数据 (中断收, 任务读; 内部带超时阻塞)
 * @param physical_channel 物理通道号 (输入)
 * @param frame            输出帧缓冲区指针 (输出)
 * @return SV_OK:成功读到一帧, SV_CAN_ERROR_FIFO_EMPTY:超时且环空,
 *         SV_ERROR_PARAM:参数错误, SV_CAN_ERROR_NOT_INIT:未初始化
 *
 * @note 思澈(SiFli)平台专用: BSP层直接调用此接口读缓冲, 不走OS队列。
 *       RX 就绪信号量由本接口内部处理, 对调用方不可见, 且不暴露超时参数
 *       (等待时长取内部默认 SV_HAL_CAN_RX_WAIT_TICKS):
 *       1. OS 平台: 进入时 sv_sem_take_timeout 等待本通道信号量
 *          (ISR 每入队一帧释放一次, 计数语义与环中待读帧数一致);
 *          超时无数据返回 SV_CAN_ERROR_FIFO_EMPTY。
 *       2. 裸机平台: 无 OS 信号量, 以默认 tick 作轮询间隔直接非阻塞读环。
 *       3. 读到帧后推进 tail; 约定每通道单一消费者, 多读者需自行加锁。
 */
EXTERN_SV_HAL_CAN sv_can_err_t hal_can_read_msg(sv_hal_can_channel_t physical_channel,
                                                 sv_can_message_t *frame);

/**
 * @brief 查询CAN发送邮箱是否空闲(可写入)
 * @param physical_channel 物理通道号 (输入)
 * @return SV_TRUE: 发送邮箱空闲(可写), SV_FALSE: 邮箱忙/通道无效
 */
EXTERN_SV_HAL_CAN sv_bool_t hal_can_is_tx_idle(sv_hal_can_channel_t physical_channel);


#ifdef __cplusplus
}
#endif

#endif /* SV_HAL_CAN_H */
