/**
 * @file sv_bsp_sleep_cfg.c
 * @brief 休眠板级配置实现
 * @date 2026-08-24
 */

#include "sv_bsp_sleep_cfg.h"
#include "sv_bsp_common_cfg.h"   /* 引入 SV_SLEEP_CHx_*_CFG 板级配置宏 */
#include "hal_sleep.h"

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/**
 * @brief 休眠唤醒通道映射配置表
 * @note 定义板载所有休眠唤醒通道的硬件映射和默认参数
 *       默认唤醒脚: PB59 (AON wakeup pin 5), 上升沿唤醒
 */
static const sv_bsp_sleep_wakeup_map_t s_sleep_wakeup_map_table[SV_BSP_SLEEP_WAKEUP_CH_MAX] = {

    /* 唤醒通道0 - PB59 */
    {
        .logical_ch      = SV_BSP_SLEEP_WAKEUP_CH0,        /* 逻辑通道0 */
        .physical_ch     = SV_SLEEP_CH0_PHYSICAL_CH_CFG,   /* 物理通道(对应 s_sleep_resource 下标) */
        .gpio_pin        = SV_SLEEP_CH0_GPIO_PIN_CFG,      /* RT-Thread pin: PB59 */
        .gpio_pull       = SV_SLEEP_CH0_GPIO_PULL_CFG,     /* 引脚上下拉: 下拉 */
    },

    /* 唤醒通道1 - PB57 */
    {
        .logical_ch      = SV_BSP_SLEEP_WAKEUP_CH1,        /* 逻辑通道1 */
        .physical_ch     = SV_SLEEP_CH1_PHYSICAL_CH_CFG,   /* 物理通道(对应 s_sleep_resource 下标) */
        .gpio_pin        = SV_SLEEP_CH1_GPIO_PIN_CFG,      /* RT-Thread pin: PB57 */
        .gpio_pull       = SV_SLEEP_CH1_GPIO_PULL_CFG,     /* 引脚上下拉: 下拉 */
    },
};

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 根据BSP层唤醒通道ID获取休眠唤醒映射信息
 * @param ch BSP层唤醒通道ID (输入)
 * @return 映射信息指针，NULL表示未找到
 * @note 此函数供BSP层内部使用
 */
const sv_bsp_sleep_wakeup_map_t* sv_bsp_sleep_cfg_get_wakeup_map(sv_uint8_t ch)
{
    if (ch >= SV_BSP_SLEEP_WAKEUP_CH_MAX) {
        return SV_NULL;
    }

    return &s_sleep_wakeup_map_table[ch];
}
