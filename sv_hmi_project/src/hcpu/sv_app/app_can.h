/**
 * @file app_can.h
 * @brief CAN通信应用层接口定义
 * @date 2026-07-01
 *
 * @note 调用链: App → Server → BSP → HAL
 *       App 层只通过 Server 层接口操作 CAN，不直接调用 BSP/HAL
 */

#ifndef APP_CAN_H
#define APP_CAN_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "sv_server_can.h"
#include "sv_bsp_can_cfg.h"   /* 引入 sv_bsp_can_channel_t / SV_BSP_CAN_CHANNELx 定义 */

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_APP_CAN extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief 应用层CAN通道枚举
 * @note 直接映射 Server 层通道号
 */
typedef enum {
    APP_CAN_CH0 = SV_BSP_CAN_CHANNEL0,    /* CAN通道0 */
    APP_CAN_CH1 = SV_BSP_CAN_CHANNEL1,    /* CAN通道1 */
} app_can_channel_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 初始化CAN通信模块
 * @details 启动 Server 层自治轮询线程，获取板载默认配置，构建通道配置并调用
 *          Server 层初始化和启动。后续收发仅需调用 read_msg/write_msg。
 */
EXTERN_APP_CAN void app_can_init(void);

/**
 * @brief 初始化 CAN 周期发送 (独立函数, 内部创建高优先级线程)
 * @details 基于通用周期调度库, 注册 5/10/15/20/50/100ms 六路周期帧,
 *          相位偏移由库自动分配, 业务无需关心
 * @note 与 app_can_init() 完全解耦, 不被其内部调用,
 *       需由业务在初始化流程中显式调用 (建议放在 app_can_init() 之后)
 * @warning 调用前置条件: 必须已完成 sv_server_can_start(),
 *          否则发送接口会因通道未启动而失败
 */
EXTERN_APP_CAN void app_can_period_tx_init_demo(void);

/**
 * @brief 初始化倒计时演示 (独立函数, 内部创建线程)
 * @details 基于通用倒计时库创建实例, 注册 100ms / 500ms / 1s 三个周期事件,
 *          并创建 10ms 心跳线程: 周期 tick + 查询到期事件并打印
 * @note 与 app_can_init() 完全解耦, 不被其内部调用,
 *       需由业务在初始化流程中显式调用
 * @warning 该倒计时实例只由本函数创建的线程 tick 与查询
 */
EXTERN_APP_CAN void app_can_countdown_demo_init(void);

/**
 * @brief CAN1 通道初始化 (指定管脚)
 * @note  管脚: PA00 → CAN1_TXD(TX), PA03 → CAN1_RXD(RX)
 */
EXTERN_APP_CAN void app_can1_pa00_tx_pa03_rx_init(void);

/**
 * @brief CAN2 通道初始化 (指定管脚)
 * @note  管脚: PA02 → CAN2_RXD(RX), PA11 → CAN2_TXD(TX)
 */
EXTERN_APP_CAN void app_can2_pa02_rx_pa11_tx_init(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_CAN_H */
