/**
 * @file sv_bsp_pwm_out_cfg.c
 * @brief PWM输出配置管理模块
 * @date 2025-03-20
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_bsp_pwm_out_cfg.h"
#include "sv_bsp_common_cfg.h"   /* 引入 SV_PWM_*_CFG 板级配置宏 */

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */
/**
 * @brief PWM输出通道映射表大小
 */
#define PWM_CHANNEL_MAP_SIZE    (sizeof(s_pwm_out_channel_map) / sizeof(s_pwm_out_channel_map[0]))

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/**
 * @brief PWM输出通道完整配置表（全量预定义）
 * @note 定义板载所有PWM输出通道的完整配置（共8个）
 *       包含通道映射、定时器信息和PWM参数的所有信息
 *       根据实际硬件原理图修改配置参数
 */
static const sv_bsp_pwm_out_channel_map_t s_pwm_out_channel_map[] = {
    /* 逻辑通道 | 物理通道 | GPIO引脚 | 复用功能 */
    {
        .logical_ch  = BSP_PWM_OUT_CHANNEL0,              /* PWM 逻辑通道: 通道0 */
        .physical_ch = SV_PWM_CH0_PHYSICAL_CH_CFG,        /* 物理通道号: GPTMR2_COMP_4 */
        .gpio_pin    = SV_PWM_CH0_GPIO_PIN_CFG,           /* PWM0 物理GPIO引脚号: 42 */
        .gpio_func   = SV_PWM_CH0_GPIO_FUNC_CFG,          /* 引脚复用功能: GPTMR2_COMP_4 */
    },   /* PWM输出0 */
    {
        .logical_ch  = BSP_PWM_OUT_CHANNEL1,              /* PWM 逻辑通道: 通道1 */
        .physical_ch = SV_PWM_CH1_PHYSICAL_CH_CFG,        /* 物理通道号: GPTMR1_COMP_2 */
        .gpio_pin    = SV_PWM_CH1_GPIO_PIN_CFG,           /* PWM1 物理GPIO引脚号: 51(PA51) */
        .gpio_func   = SV_PWM_CH1_GPIO_FUNC_CFG,          /* 引脚复用功能: GPTMR1_COMP_2 */
    },   /* PWM输出1 */
    {
        .logical_ch  = BSP_PWM_OUT_CHANNEL2,              /* PWM 逻辑通道: 通道2 */
        .physical_ch = SV_PWM_CH2_PHYSICAL_CH_CFG,        /* 物理通道号: GPTMR3_COMP_1 */
        .gpio_pin    = SV_PWM_CH2_GPIO_PIN_CFG,           /* PWM2 物理GPIO引脚号: 96(PB00) */
        .gpio_func   = SV_PWM_CH2_GPIO_FUNC_CFG,          /* 引脚复用功能: GPTMR3_COMP_1 */
    },   /* PWM输出2 */
};

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 根据BSP层通道ID获取PWM通道映射信息
 * @param[in] channel BSP层通道ID
 * @return 映射信息指针，NULL表示未找到
 * @details 遍历PWM通道映射表，查找指定逻辑通道号对应的完整配置信息
 */
const sv_bsp_pwm_out_channel_map_t* sv_bsp_pwm_out_cfg_get_channel_map(sv_uint8_t channel)
{
    /* 遍历查找匹配的通道ID */
    for (sv_uint32_t i = 0; i < PWM_CHANNEL_MAP_SIZE; i++) {
        if (s_pwm_out_channel_map[i].logical_ch == channel) {
            return &s_pwm_out_channel_map[i];
        }
    }
    return NULL;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */
/* 无 */
