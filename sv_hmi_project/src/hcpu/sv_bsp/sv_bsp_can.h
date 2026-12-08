/**
 * @file sv_bsp_can.h
 * @brief CAN板级支持包接口定义
 * @date 2026-04-21
 */

#ifndef SV_BSP_CAN_H
#define SV_BSP_CAN_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_bsp_common_cfg.h"
#include "common_typedefs.h"
#include "sever_common_can.h"
#include "sv_bsp_can_cfg.h"
#include "bsp_common_can.h"
#include "sv_os.h"             /* sv_sem_t (非裸机后端) */


/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_BSP_CAN       extern
#define SV_BSP_CAN_CHANNEL_MAX  8

/** @brief FreeRTOS接收队列深度(每通道独立, ISR写入/Server读取) */
#define SV_BSP_CAN_QUEUE_DEPTH  32

/** @brief 单通道最大支持的标准帧ID数量 (BSP分类缓存) */
#define SV_BSP_CAN_MAX_STD_IDS  32
/** @brief 单通道最大支持的扩展帧ID数量 (BSP分类缓存) */
#define SV_BSP_CAN_MAX_EXT_IDS  32

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: BSP 层类型 (sv_bsp_can_default_cfg_t / sv_bsp_can_channel_t /
 *     sv_bsp_can_map_t) 已上移至 bsp_common_can.h,
 *     本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化CAN通道(引脚+调用HAL init + 创建接收队列)
 * @param cfg 板载默认配置 + 本次初始化入参 (输入)
 *            含 通道参数(parm: 通道/波特率/CANFD/模式) + RX 标准帧/扩展帧ID列表
 * @return sv_int8_t: SV_CAN_OK=成功, 其他=失败
 * @note RX ID 列表由上层(Server)预先按帧格式分类后填充,
 *       BSP 直接将其写入 MCAN 硬件滤波器, 不在本层做ID分类
 */
EXTERN_SV_BSP_CAN sv_can_err_t sv_bsp_can_channel_init(const sv_bsp_can_default_cfg_t *cfg);

/**
 * @brief 反初始化单通道(销毁队列+释放GPIO/HAL资源)
 * @param channel CAN通道号 (输入)
 * @return sv_int8_t: SV_CAN_OK=成功, 其他=失败
 */
EXTERN_SV_BSP_CAN sv_can_err_t sv_bsp_can_channel_deinit(sv_uint8_t channel);

/**
 * @brief 从通道接收队列中读取一帧数据(Server层调用)
 * @param channel CAN通道号 (输入)
 * @param frame   输出帧缓冲区指针 (输出)
 * @return SV_CAN_OK=成功读到帧, SV_CAN_ERROR_FIFO_EMPTY=超时/队列空, 其他=参数错误
 *
 * @note 内部阻塞读取: RX就绪信号量由 HAL 层在 sv_bsp_can_read_msg 内部处理,
 *       对调用方不可见, 且不暴露超时参数(等待时长取 HAL 内部默认)。
 *       Server层直接调用即可, 无帧时退化为周期轮询。
 */
EXTERN_SV_BSP_CAN sv_can_err_t sv_bsp_can_read_msg(sv_uint8_t channel,
                                                sv_can_message_t *frame);

/**
 * @brief 启动CAN通道(使能中断, 开始接收数据)
 * @param channel CAN通道号 (输入)
 * @return sv_int8_t: SV_CAN_OK=成功, 其他=失败
 */
EXTERN_SV_BSP_CAN sv_can_err_t sv_bsp_can_start(sv_uint8_t channel);

/**
 * @brief 停止CAN通道(禁用中断, 停止接收数据)
 * @param channel CAN通道号 (输入)
 * @return sv_int8_t: SV_CAN_OK=成功, 其他=失败
 */
EXTERN_SV_BSP_CAN sv_can_err_t sv_bsp_can_stop(sv_uint8_t channel);

/**
 * @brief 发送CAN消息(通道映射+调用HAL写入TX FIFO)
 * @param channel CAN逻辑通道号 (输入)
 * @param frame   待发送的CAN帧指针 (输入)
 * @return SV_CAN_OK:成功, SV_BSP_CAN_ERROR_PARAM:参数错误, SV_BSP_CAN_ERROR:无效通道/HAL失败
 *
 * @note 内部流程:
 *       1. 逻辑通道→物理通道映射(查找s_can_info[].physical_channel)
 *       2. 调用hal_can_write_msg()写入MCAN硬件TX FIFO
 */
EXTERN_SV_BSP_CAN sv_can_err_t sv_bsp_can_write_msg(sv_uint8_t channel,
                                                const sv_can_message_t *frame);

/**
 * @brief 查询CAN发送邮箱是否空闲(可写入)
 * @param channel CAN逻辑通道号 (输入)
 * @return SV_TRUE: 发送邮箱空闲(可写), SV_FALSE: 邮箱忙/通道无效
 *
 * @note Server 层发送前应先调用本接口, 空闲才下发, 避免触发 HAL_BUSY。
 */
EXTERN_SV_BSP_CAN sv_bool_t sv_bsp_can_is_tx_idle(sv_uint8_t channel);

/**
 * @brief 获取CAN板载默认配置
 * @param channel CAN通道号
 * @return 默认配置指针，NULL表示通道号无效
 * @note 不同通道可拥有独立的默认配置
 */
EXTERN_SV_BSP_CAN const sv_bsp_can_default_cfg_t *sv_bsp_can_get_default_cfg(sv_uint8_t channel);

#ifdef __cplusplus
}
#endif

#endif /* SV_BSP_CAN_H */
