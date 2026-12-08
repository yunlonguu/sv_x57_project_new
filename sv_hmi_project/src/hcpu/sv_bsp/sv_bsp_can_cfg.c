/**
 * @file sv_bsp_can_cfg.c
 * @brief CAN板级配置实现，提供CAN配置表和通道映射管理
 * @date 2026-03-20
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include <string.h>
#include "sv_bsp_can_cfg.h"
#include "sv_bsp_common_cfg.h"   /* 引入 SV_CAN_CHx_*_CFG 板级配置宏 */

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** @brief CAN通道映射表大小 */
#define CAN_MAP_SIZE  (sizeof(s_can_map) / sizeof(s_can_map[0]))

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/**
 * @brief CAN配置表
 * @note 根据硬件原理图配置，包含逻辑/物理通道映射及引脚信息
 *       logical_channel: App层/BSP层通道号
 *       physical_channel: HAL层MCU实际CAN通道号
 */
static const sv_bsp_can_map_t s_can_map[] = {
    {
        /* CAN0: 逻辑通道→hwp_can1(MCAN1), TX=PA00, RX=PA03, 无STBY */
        .logical_channel  = SV_BSP_CAN_CHANNEL0,             /* 逻辑通道0 (App/BSP层通道号) */
        .physical_channel = SV_CAN_CH0_PHYSICAL_CH_CFG,      /* 物理通道号: MCAN1 */
        .tx_pin           = SV_CAN_CH0_TX_PIN_CFG,           /* TX 引脚号: PA00 */
        .tx_func          = SV_CAN_CH0_TX_FUNC_CFG,          /* TX 引脚复用功能 */
        .rx_pin           = SV_CAN_CH0_RX_PIN_CFG,           /* RX 引脚号: PA03 */
        .rx_func          = SV_CAN_CH0_RX_FUNC_CFG,          /* RX 引脚复用功能 */
        .stby_pin         = SV_CAN_CH0_STBY_PIN_CFG,         /* STBY 引脚号: 无 */
        .stby_func        = SV_CAN_CH0_STBY_FUNC_CFG,        /* STBY 引脚复用(无) */
    },
    {
        /* CAN1: 逻辑通道→hwp_can2(MCAN2), TX=PA11, RX=PA02, 无STBY */
        .logical_channel  = SV_BSP_CAN_CHANNEL1,             /* 逻辑通道1 (App/BSP层通道号) */
        .physical_channel = SV_CAN_CH1_PHYSICAL_CH_CFG,      /* 物理通道号: MCAN2 */
        .tx_pin           = SV_CAN_CH1_TX_PIN_CFG,           /* TX 引脚号: PA11 */
        .tx_func          = SV_CAN_CH1_TX_FUNC_CFG,          /* TX 引脚复用功能 */
        .rx_pin           = SV_CAN_CH1_RX_PIN_CFG,           /* RX 引脚号: PA02 */
        .rx_func          = SV_CAN_CH1_RX_FUNC_CFG,          /* RX 引脚复用功能 */
        .stby_pin         = SV_CAN_CH1_STBY_PIN_CFG,         /* STBY 引脚号: 无 */
        .stby_func        = SV_CAN_CH1_STBY_FUNC_CFG,        /* STBY 引脚复用(无) */
    },
};

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 根据通道号获取CAN映射信息
 * @param channel CAN通道号
 * @return 映射信息指针，NULL表示未找到
 * 
 * @details 此函数遍历通道映射表，查找指定通道对应的映射信息
 */
const sv_bsp_can_map_t* sv_bsp_can_cfg_get_map(sv_uint32_t channel)
{
    /* 遍历查找匹配的通道(按逻辑通道号) */
    for (sv_uint32_t i = 0; i < CAN_MAP_SIZE; i++) {
        if (s_can_map[i].logical_channel == channel) {
            return &s_can_map[i];
        }
    }
    return NULL;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */
