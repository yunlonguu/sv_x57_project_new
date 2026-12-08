/**
 * @file sever_common_can.h
 * @brief CAN Server 层公共类型定义
 * @date 2026-01-13
 *
 * @note CAN 跨层共享类型 (sv_can_err_t / sv_can_mode_t / sv_can_message_t /
 *       sv_can_cfg_t 等无前缀类型) 已下移至通用层 common_can.h;
 *       本文件存放 Server 层专属类型 (sv_server_can_default_cfg_t)。
 */

#ifndef SEVER_COMMON_CAN_H
#define SEVER_COMMON_CAN_H

#include "common_typedefs.h"
#include "common_can.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief Server层CAN默认配置结构体 (通道参数 + ID配置表一体化, 通道初始化唯一入参)
 * @note 与BSP层共用公共层 sv_can_cfg_t 作为通道参数, 不再各自展开同一组字段;
 *       RX/TX 配置表指针由上层(App/板级)填充, Server 层只借用, 不持有表数据
 */
typedef struct {
    sv_can_cfg_t                             parm;             /* CAN通用配置参数 */
    const sv_can_rx_config_item_t           *rx_config_items; /* RX接收配置表指针 */
    sv_uint8_t                               rx_config_count;  /* RX配置数量    */
    const sv_can_tx_config_item_t           *tx_config_items; /* TX发送配置表指针 */
    sv_uint8_t                               tx_config_count;  /* TX配置数量    */
} sv_server_can_default_cfg_t;

#ifdef __cplusplus
}
#endif

#endif /* SEVER_COMMON_CAN_H */
