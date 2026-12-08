/**
 * @file sv_bsp_adc_cfg.c
 * @brief ADC板级配置实现，提供ADC配置表和通道映射管理
 * @date 2026-03-20
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_bsp_adc_cfg.h"
#include "sv_bsp_common_cfg.h"   /* 引入 SV_ADC_*_CFG 板级配置宏 */

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** @brief ADC通道映射表大小 */
#define ADC_CHANNEL_MAP_SIZE  (sizeof(s_adc_channel_map) / sizeof(s_adc_channel_map[0]))

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/**
 * @brief ADC通道完整配置表（全量预定义）
 * @note 定义板载所有ADC通道的完整配置（共16个）
 *       包含通道映射和组配置的所有信息
 *       根据实际硬件原理图修改配置参数
 */
static const sv_bsp_adc_channel_map_t s_adc_channel_map[] = {
    {
        .logical_ch     = BSP_ADC_CHANNEL0,          /* 逻辑通道0 */
        .gpio_pin       = SV_ADC_CH0_GPIO_PIN_CFG,   /* 复用GPIO引脚号(134=PB38) */
        .physical_ch    = SV_ADC_CH0_PHYSICAL_CH_CFG,/* 统一物理通道号(GPADC_CH6) */
    },
    {
        .logical_ch     = BSP_ADC_CHANNEL1,          /* 逻辑通道1 */
        .gpio_pin       = SV_ADC_CH1_GPIO_PIN_CFG,   /* 复用GPIO引脚号(130=PB34) */
        .physical_ch    = SV_ADC_CH1_PHYSICAL_CH_CFG,/* 统一物理通道号(GPADC_CH2) */
    },
};

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 根据BSP层通道ID获取ADC通道映射信息
 * @param[in] channel BSP层通道ID
 * @return 映射信息指针，NULL表示未找到
 * @details 遍历ADC通道映射表，查找指定逻辑通道号对应的完整配置信息
 */
const sv_bsp_adc_channel_map_t* sv_bsp_adc_cfg_get_channel_map(sv_uint8_t channel)
{
    /* 遍历查找匹配的通道ID */
    for (sv_uint32_t i = 0; i < ADC_CHANNEL_MAP_SIZE; i++) {
        if (s_adc_channel_map[i].logical_ch == channel) {
            return &s_adc_channel_map[i];
        }
    }
    return NULL;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */
/* 无 */
