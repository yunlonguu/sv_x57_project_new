/**
 * @file sv_bsp_io_out_cfg.c
 * @brief IO输出板级配置实现，提供IO输出引脚配置表和映射管理
 * @date 2026-03-20
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_bsp_io_out.h"
#include "sv_bsp_common_cfg.h"   /* 引入 SV_IO_OUT_PIN0_*_CFG 板级配置宏 */

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** @brief IO输出引脚映射表大小 */
#define IO_OUT_PIN_MAP_SIZE  (sizeof(s_io_out_pin_map) / sizeof(s_io_out_pin_map[0]))

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/**
 * @brief IO输出引脚配置表
 * @note 板上IO输出引脚共12个(通道0~7 通用 + 8~11 系统电源控制), 根据硬件原理图修改物理引脚/上下拉/输出类型
 */
static const sv_bsp_io_out_pin_map_t s_io_out_pin_map[] = {
    {
        .logical_channel = SV_BSP_IO_OUT_CHANNEL0,           /* 逻辑通道: 通道0 */
        .physical_pin = SV_IO_OUT_PIN0_GPIO_PIN_CFG,         /* 物理GPIO引脚号: 124(PB28) */
        .pull_config = SV_IO_OUT_PIN0_PULL_CFG,              /* 上下拉配置: 无 */
        .out_type = SV_IO_OUT_PIN0_OUT_TYPE_CFG,             /* 输出类型: 推挽 */
    },
    {
        .logical_channel = SV_BSP_IO_OUT_CHANNEL1,           /* 逻辑通道: 通道1 */
        .physical_pin = SV_IO_OUT_PIN1_GPIO_PIN_CFG,         /* 物理GPIO引脚号: 待按原理图确认 */
        .pull_config = SV_IO_OUT_PIN1_PULL_CFG,              /* 上下拉配置: 无 */
        .out_type = SV_IO_OUT_PIN1_OUT_TYPE_CFG,             /* 输出类型: 推挽 */
    },
    {
        .logical_channel = SV_BSP_IO_OUT_CHANNEL2,           /* 逻辑通道: 通道2 */
        .physical_pin = SV_IO_OUT_PIN2_GPIO_PIN_CFG,         /* 物理GPIO引脚号: 待按原理图确认 */
        .pull_config = SV_IO_OUT_PIN2_PULL_CFG,              /* 上下拉配置: 无 */
        .out_type = SV_IO_OUT_PIN2_OUT_TYPE_CFG,             /* 输出类型: 推挽 */
    },
    {
        .logical_channel = SV_BSP_IO_OUT_CHANNEL3,           /* 逻辑通道: 通道3 */
        .physical_pin = SV_IO_OUT_PIN3_GPIO_PIN_CFG,         /* 物理GPIO引脚号: 待按原理图确认 */
        .pull_config = SV_IO_OUT_PIN3_PULL_CFG,              /* 上下拉配置: 无 */
        .out_type = SV_IO_OUT_PIN3_OUT_TYPE_CFG,             /* 输出类型: 推挽 */
    },
    {
        .logical_channel = SV_BSP_IO_OUT_CHANNEL4,           /* 逻辑通道: 通道4 */
        .physical_pin = SV_IO_OUT_PIN4_GPIO_PIN_CFG,         /* 物理GPIO引脚号: 154(PB58 WIFI/BT_EN), WiFi模组专用 */
        .pull_config = SV_IO_OUT_PIN4_PULL_CFG,              /* 上下拉配置: 无 */
        .out_type = SV_IO_OUT_PIN4_OUT_TYPE_CFG,             /* 输出类型: 推挽 */
    },
    {
        .logical_channel = SV_BSP_IO_OUT_CHANNEL5,           /* 逻辑通道: 通道5 */
        .physical_pin = SV_IO_OUT_PIN5_GPIO_PIN_CFG,         /* 物理GPIO引脚号: 155(PB59 MCU_WAKE_BT), WiFi模组专用 */
        .pull_config = SV_IO_OUT_PIN5_PULL_CFG,              /* 上下拉配置: 无 */
        .out_type = SV_IO_OUT_PIN5_OUT_TYPE_CFG,             /* 输出类型: 推挽 */
    },
    {
        .logical_channel = SV_BSP_IO_OUT_CHANNEL6,           /* 逻辑通道: 通道6 */
        .physical_pin = SV_IO_OUT_PIN6_GPIO_PIN_CFG,         /* 物理GPIO引脚号: 待按原理图确认 */
        .pull_config = SV_IO_OUT_PIN6_PULL_CFG,              /* 上下拉配置: 无 */
        .out_type = SV_IO_OUT_PIN6_OUT_TYPE_CFG,             /* 输出类型: 推挽 */
    },
    {
        .logical_channel = SV_BSP_IO_OUT_CHANNEL7,           /* 逻辑通道: 通道7 */
        .physical_pin = SV_IO_OUT_PIN7_GPIO_PIN_CFG,         /* 物理GPIO引脚号: 待按原理图确认 */
        .pull_config = SV_IO_OUT_PIN7_PULL_CFG,              /* 上下拉配置: 无 */
        .out_type = SV_IO_OUT_PIN7_OUT_TYPE_CFG,             /* 输出类型: 推挽 */
    },
    {
        .logical_channel = SV_BSP_IO_OUT_CHANNEL8,           /* 逻辑通道: 通道8 (电源控制) */
        .physical_pin = SV_IO_OUT_PIN8_GPIO_PIN_CFG,         /* 物理GPIO引脚号: 91(PA91 PWR_CTR) */
        .pull_config = SV_IO_OUT_PIN8_PULL_CFG,              /* 上下拉配置: 无 */
        .out_type = SV_IO_OUT_PIN8_OUT_TYPE_CFG,             /* 输出类型: 推挽 */
    },
    {
        .logical_channel = SV_BSP_IO_OUT_CHANNEL9,           /* 逻辑通道: 通道9 (电源控制) */
        .physical_pin = SV_IO_OUT_PIN9_GPIO_PIN_CFG,         /* 物理GPIO引脚号: 147(PB51 VCC_3V3_EN) */
        .pull_config = SV_IO_OUT_PIN9_PULL_CFG,              /* 上下拉配置: 无 */
        .out_type = SV_IO_OUT_PIN9_OUT_TYPE_CFG,             /* 输出类型: 推挽 */
    },
    {
        .logical_channel = SV_BSP_IO_OUT_CHANNEL10,          /* 逻辑通道: 通道10 (电源控制) */
        .physical_pin = SV_IO_OUT_PIN10_GPIO_PIN_CFG,        /* 物理GPIO引脚号: 148(PB52 VCC_1V2_EN) */
        .pull_config = SV_IO_OUT_PIN10_PULL_CFG,             /* 上下拉配置: 无 */
        .out_type = SV_IO_OUT_PIN10_OUT_TYPE_CFG,            /* 输出类型: 推挽 */
    },
    {
        .logical_channel = SV_BSP_IO_OUT_CHANNEL11,          /* 逻辑通道: 通道11 (电源控制) */
        .physical_pin = SV_IO_OUT_PIN11_GPIO_PIN_CFG,        /* 物理GPIO引脚号: 120(PB24 USB_PWR_EN) */
        .pull_config = SV_IO_OUT_PIN11_PULL_CFG,             /* 上下拉配置: 无 */
        .out_type = SV_IO_OUT_PIN11_OUT_TYPE_CFG,            /* 输出类型: 推挽 */
    },
};

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 根据BSP层引脚ID获取GPIO映射信息
 * @param channel IO输出逻辑通道号
 * @return 映射信息指针，NULL表示未找到
 * 
 * @details 此函数遍历引脚映射表，查找指定逻辑通道对应的映射信息
 */
const sv_bsp_io_out_pin_map_t* sv_bsp_io_out_cfg_get_pin_map(sv_uint8_t channel)
{
    /* 遍历查找匹配的逻辑通道 */
    for (sv_uint32_t i = 0; i < IO_OUT_PIN_MAP_SIZE; i++) {
        if (s_io_out_pin_map[i].logical_channel == channel) {
            return &s_io_out_pin_map[i];
        }
    }
    return NULL;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */
