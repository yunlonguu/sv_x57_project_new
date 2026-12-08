/**
 * @file sv_bsp_io_in_cfg.c
 * @brief IO输入板级配置实现，物理IO资源池和映射管理
 * @date 2026-03-23
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_bsp_common_cfg.h"
#include "sv_bsp_io_in_cfg.h"
#include <string.h>

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** @brief 自动计算物理IO资源池大小 */
#define BSP_IO_IN_PHYSICAL_COUNT  (sizeof(s_physical_io_map) / sizeof(s_physical_io_map[0]))

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/**
 * @brief 物理IO资源池定义（全量预定义）
 * @note 定义板上所有可用的IO输入引脚（共8个）
 *       根据实际硬件原理图修改GPIO引脚号
 */
static const sv_bsp_io_in_map_t s_physical_io_map[] = {
    {
        .logical_channel = SV_BSP_IO_IN_CHANNEL0,       /* 逻辑通道: 通道0 */
        .physical_pin    = SV_IO_IN_PIN0_GPIO_PIN_CFG,  /* 物理GPIO引脚号: 125(PB29) */
        .is_mapped       = SV_FALSE,                    /* 初始未映射 */
    },
    {
        .logical_channel = SV_BSP_IO_IN_CHANNEL1,       /* 逻辑通道: 通道1 */
        .physical_pin    = SV_IO_IN_PIN1_GPIO_PIN_CFG,  /* 物理GPIO引脚号: 28 */
        .is_mapped       = SV_FALSE,                    /* 初始未映射 */
    },
    {
        .logical_channel = SV_BSP_IO_IN_CHANNEL2,       /* 逻辑通道: 通道2 */
        .physical_pin    = SV_IO_IN_PIN2_GPIO_PIN_CFG,  /* 物理GPIO引脚号: 103 */
        .is_mapped       = SV_FALSE,                    /* 初始未映射 */
    },
    {
        .logical_channel = SV_BSP_IO_IN_CHANNEL3,       /* 逻辑通道: 通道3 */
        .physical_pin    = SV_IO_IN_PIN3_GPIO_PIN_CFG,  /* 物理GPIO引脚号: 153(PB57 WIFI_WAKE_HOST), WiFi模组专用 */
        .is_mapped       = SV_FALSE,                    /* 初始未映射 */
    },
    {
        .logical_channel = SV_BSP_IO_IN_CHANNEL4,       /* 逻辑通道: 通道4 */
        .physical_pin    = SV_IO_IN_PIN4_GPIO_PIN_CFG,  /* 物理GPIO引脚号: 待按原理图确认 */
        .is_mapped       = SV_FALSE,                    /* 初始未映射 */
    },
    {
        .logical_channel = SV_BSP_IO_IN_CHANNEL5,       /* 逻辑通道: 通道5 */
        .physical_pin    = SV_IO_IN_PIN5_GPIO_PIN_CFG,  /* 物理GPIO引脚号: 待按原理图确认 */
        .is_mapped       = SV_FALSE,                    /* 初始未映射 */
    },
    {
        .logical_channel = SV_BSP_IO_IN_CHANNEL6,       /* 逻辑通道: 通道6 */
        .physical_pin    = SV_IO_IN_PIN6_GPIO_PIN_CFG,  /* 物理GPIO引脚号: 待按原理图确认 */
        .is_mapped       = SV_FALSE,                    /* 初始未映射 */
    },
    {
        .logical_channel = SV_BSP_IO_IN_CHANNEL7,       /* 逻辑通道: 通道7 */
        .physical_pin    = SV_IO_IN_PIN7_GPIO_PIN_CFG,  /* 物理GPIO引脚号: 待按原理图确认 */
        .is_mapped       = SV_FALSE,                    /* 初始未映射 */
    },
};

/**
 * @brief 已配置IO计数
 */
static sv_uint8_t s_used_count = 0;

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 根据逻辑通道号获取IO输入映射信息
 * @param[in] channel IO输入逻辑通道号
 * @return 映射信息指针，NULL表示未找到
 */
const sv_bsp_io_in_map_t* sv_bsp_io_in_cfg_get_pin_map(sv_uint8_t channel)
{
    sv_uint32_t i;

    /* 遍历查找匹配的逻辑通道 */
    for (i = 0; i < BSP_IO_IN_PHYSICAL_COUNT; i++) {
        if (s_physical_io_map[i].logical_channel == channel) {
            return &s_physical_io_map[i];
        }
    }

    return NULL;
}

/**
 * @brief 获取已配置的IO数量
 * @return 已配置的IO数量
 */
sv_uint8_t sv_bsp_io_in_cfg_get_used_count(void)
{
    return s_used_count;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */
/* 无 */
