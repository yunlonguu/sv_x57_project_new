/**
 * @file sv_bsp_pulse_in_cfg.c
 * @brief 脉冲输入板级配置实现，提供脉冲输入通道配置表和默认配置管理
 * @date 2026-03-20
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_pulse_in.h"
#include "sv_bsp_pulse_in_cfg.h"
#include "sv_bsp_common_cfg.h"   /* 引入 SV_PULSE_IN_CHx_*_CFG 板级配置宏 */

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** @brief 脉冲输入通道映射表大小 */
#define PULSE_IN_CHANNEL_MAP_SIZE  (sizeof(s_pulse_in_channel_map) / sizeof(s_pulse_in_channel_map[0]))

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/**
 * @brief 脉冲输入通道预设配置表（全量预定义）
 * @note 定义板载所有脉冲输入通道 (默认 1 个, 其余逻辑通道预留)
 *       定时器选择规则: board.conf 已占用 GPTIM1~4 (RT hwtimer),
 *       故 physical_ch 只能用 16~27 (GPTIM5 / ATIM1 / ATIM2).
 *       HAL 依据 physical_ch 自行查资源表决定 GPIO 复用功能(AF),
 *       因此 gpio_pin 必须是原理图上真正连到该 physical_ch 对应
 *       AF 的引脚 —— 请按实际硬件原理图核对 !
 */
static const sv_bsp_pulse_in_map_t s_pulse_in_channel_map[] = {
    {
        .logical_ch     = BSP_PULSE_IN_CHANNEL0,
        .gpio_pin       = SV_PULSE_IN_CH0_GPIO_PIN_CFG,
        .gpio_func      = SV_PULSE_IN_CH0_GPIO_FUNC_CFG,            /* 仅文档参考, 实际 AF 由 HAL 按 physical_ch 决定 */
        .physical_ch    = SV_PULSE_IN_CH0_PHYSICAL_CH_CFG,          /* GPTMR3 = GPTIM3, CAPT_2 = CH2 (PB_01) */
    },
};

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 获取脉冲输入预设配置表
 * @param config 配置表指针（输出参数）
 * @param count 请求的通道数量
 * @return 实际复制的通道数量，SV_PULSE_IN_ERROR_PARAM:参数错误
 * 
 * @details 此函数执行以下操作：
 *   1. 计算实际可复制的通道数量
 *   2. 复制预设配置到输出参数
 *   3. 返回实际复制的通道数量
 */
int bsp_pulse_in_cfg_get_table(sv_bsp_pulse_in_map_t *config, sv_uint32_t count)
{
    /* 参数校验 */
    if (config == NULL) {
        return SV_PULSE_IN_ERROR_PARAM;
    }

    /* 计算实际复制数量 */
    sv_uint32_t copy_count = (count < PULSE_IN_CHANNEL_MAP_SIZE) ? count : PULSE_IN_CHANNEL_MAP_SIZE;

    /* 复制配置信息 */
    for (sv_uint32_t i = 0; i < copy_count; i++) {
        config[i] = s_pulse_in_channel_map[i];
    }
    
    return copy_count;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */
/* 无 */
