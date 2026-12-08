/**
 * @file hal_common_can.h
 * @brief CAN HAL层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 */

#ifndef HAL_COMMON_CAN_H
#define HAL_COMMON_CAN_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_can.h"
#include "register.h"          /* 平台类型: CAN_TypeDef / CAN_HandleTypeDef */

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_HAL_COMMON_CAN extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief HAL层CAN物理通道枚举
 * @note  枚举值直接作为 s_can_resource[] 数组下标，与物理通道一一对应：
 *        CHANNEL_0 → hwp_can1 (MCAN1)
 *        CHANNEL_1 → hwp_can2 (MCAN4)
 */
typedef enum {
    SV_HAL_CAN_CHANNEL_0 = 0,
    SV_HAL_CAN_CHANNEL_1 = 1,
    SV_HAL_CAN_CHANNEL_MAX
} sv_hal_can_channel_t;

/** @brief CAN通道硬件资源 (SICHE: CAN_TypeDef) */
typedef struct {
    CAN_TypeDef            *base;              /* 基地址                       */
    sv_uint32_t             irq_num;           /* 中断号                       */
    sv_uint32_t             clock_en;          /* 时钟使能掩码                 */
    sv_hal_can_channel_t    physical_channel;  /* 物理通道: CHANNEL_0=CAN1, CHANNEL_1=CAN2 */
    CAN_HandleTypeDef       handle;            /* HAL 句柄 (init 时填充)       */
} sv_hal_can_resource_t;

/**
 * @brief CAN硬件配置结构体
 */
typedef struct {
    sv_hal_can_channel_t physical_channel; /* 物理通道(HAL层直接使用) */
    sv_uint32_t        baudrate;         /* 波特率(bps)            */
    sv_bool_t          canfd_en;         /* CANFD使能              */
    sv_can_mode_t      mode;             /* 工作模式               */
    const sv_uint16_t *std_id_list;      /* 标准帧ID列表           */
    sv_uint8_t         std_count;        /* 标准帧ID数量           */
    const sv_uint32_t *ext_id_list;      /* 扩展帧ID列表           */
    sv_uint8_t         ext_count;        /* 扩展帧ID数量           */
} sv_hal_can_config_t;

#ifdef __cplusplus
}
#endif

#endif /* HAL_COMMON_CAN_H */
