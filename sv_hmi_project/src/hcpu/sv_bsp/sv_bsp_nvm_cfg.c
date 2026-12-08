/**
 * @file sv_bsp_nvm_cfg.c
 * @brief BSP层 NVM 板级数据查询实现 (引脚数组定义 + 查询接口)
 * @date 2026-06-08
 * @note s_board_def_table 已移至 sv_bsp_nvm.c, 通过 sv_bsp_nvm_get_default_cfg() 访问
 * @note 引脚按 NVM / 扩展NVM 两类区分, 分别提供独立查询接口
 */

#include "sv_bsp_nvm_cfg.h"
#include "sv_bsp_nvm.h"
#include "common_typedefs.h"
#include "common_log.h"
#include "sv_bsp_common_cfg.h"  /* 板级默认配置宏 (SV_NVM_I2C_*_CFG) */

 /* ======================================================================
 * ╔═══════════════════════════════════════════════════════════════════╗
 * ║ NVM 通信接口引脚编号 (板载NVM + 扩展NVM 两类)                       ║
 * ╚═══════════════════════════════════════════════════════════════════╝
 * ====================================================================== */

/**
 * @brief 板载 NVM (EEPROM I2C) 通信接口引脚编号数组
 * @note 引脚编号来自 hal_gpio_cfg.c s_hal_gpio_map 索引值
 */
static const sv_bsp_nvm_pin_item_t s_nvm_pins[] = {
    { .pin = SV_NVM_I2C_SCL_PIN_CFG, .alt_func = SV_NVM_I2C_SCL_FUNC_CFG, .pull = SV_NVM_I2C_SCL_PULL_CFG }, /* SCL (I2C0) — PF08 */
    { .pin = SV_NVM_I2C_SDA_PIN_CFG, .alt_func = SV_NVM_I2C_SDA_FUNC_CFG, .pull = SV_NVM_I2C_SDA_PULL_CFG }, /* SDA (I2C0) — PF09 */
};

/**
 * @brief MCU 扩展NVM (内部Flash) 无需外部通信引脚
 */
static const sv_bsp_nvm_pin_item_t s_ext_nvm_pins[] = {
    /* MCU 内部 Flash 由 ROM API 直接操作, 无需外部引脚 */
};

/* ======================================================================
 * ╔═══════════════════════════════════════════════════════════════════╗
 * ║ NVM 引脚映射表 (板载NVM / 扩展NVM 各一组)                           ║
 * ╚═══════════════════════════════════════════════════════════════════╝
 * ====================================================================== */

static const sv_bsp_nvm_pin_map_t s_nvm_pin_map[] = {
    {
        .pin_count = sizeof(s_nvm_pins) / sizeof(s_nvm_pins[0]),
        .pins      = s_nvm_pins,
    },
};

static const sv_bsp_nvm_pin_map_t s_ext_nvm_pin_map[] = {
    {
        .pin_count = sizeof(s_ext_nvm_pins) / sizeof(s_ext_nvm_pins[0]),
        .pins      = s_ext_nvm_pins,
    },
};

/* ======================================================================
 * 公共查询函数实现 (Public Query Functions)
 * ====================================================================== */

/**
 * @brief 获取板载 NVM 引脚映射组
 * @return 板载 NVM 引脚映射组指针 (含 pin_count/pins)
 */
const sv_bsp_nvm_pin_map_t *
    sv_bsp_nvm_cfg_get_pin_map(void)
{
    return &s_nvm_pin_map[0];
}

/**
 * @brief 获取扩展 NVM 引脚映射组
 * @return 扩展 NVM 引脚映射组指针 (含 pin_count/pins)
 */
const sv_bsp_nvm_pin_map_t *
    sv_bsp_ext_nvm_cfg_get_pin_map(void)
{
    return &s_ext_nvm_pin_map[0];
}
