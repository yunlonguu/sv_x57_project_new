/**
 * @file sv_bsp_rtc_cfg.c
 * @brief BSP层 RTC 板级管脚配置实现 (仅管脚编号, 改硬件时修改本文件)
 * @date 2026-09-02
 * @note 引脚编号仅管理原理图级, GPIO复用功能/时钟/控制器配置由 HAL 层内部完成
 * @note 本文件只放管脚配置; 设备参数(型号/内置外置/通信配置)见 sv_bsp_rtc.c
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_bsp_rtc_cfg.h"
#include "common_typedefs.h"
#include "sv_bsp_common_cfg.h"   /* 引入 SV_RTC_EXT_*_CFG 板级配置宏 */

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/**
 * @brief 内置 RTC 引脚数组 (片内外设, 无外部通信引脚)
 */
static const sv_bsp_rtc_pin_item_t s_rtc_internal_pins[] = {
    /* 内置 RTC 使用 MCU 片内外设, 无外部引脚 */
};

/**
 * @brief 外置 RTC 引脚数组 (I2C1: SCL/SDA)
 * @note 引脚编号按实际原理图修改
 */
static const sv_bsp_rtc_pin_item_t s_rtc_external_pins[] = {
    {
        .pin      = SV_RTC_EXT_SCL_PIN_CFG,   /* 外置RTC SCL 引脚号(原理图未定, 暂占位) */
        .alt_func = SV_RTC_EXT_SCL_FUNC_CFG,  /* SCL 引脚复用功能: I2C1_SCL */
        .pull     = SV_RTC_EXT_SCL_PULL_CFG   /* SCL 上下拉: 上拉 */
    },
    {
        .pin      = SV_RTC_EXT_SDA_PIN_CFG,   /* 外置RTC SDA 引脚号(原理图未定, 暂占位) */
        .alt_func = SV_RTC_EXT_SDA_FUNC_CFG,  /* SDA 引脚复用功能: I2C1_SDA */
        .pull     = SV_RTC_EXT_SDA_PULL_CFG   /* SDA 上下拉: 上拉 */
    },
};

/**
 * @brief 内置 RTC 引脚映射组
 */
static const sv_bsp_rtc_pin_map_t s_rtc_internal_pin_map = {
    .pin_count = 0U,
    .pins      = s_rtc_internal_pins
};

/**
 * @brief 外置 RTC 引脚映射组
 */
static const sv_bsp_rtc_pin_map_t s_rtc_external_pin_map = {
    .pin_count = (sv_uint8_t)(sizeof(s_rtc_external_pins) / sizeof(s_rtc_external_pins[0])),
    .pins      = s_rtc_external_pins
};

/* ======================================================================
 * 全局函数声明 (Global Function Declarations)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */
/* 无 */

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 获取内置 RTC 引脚映射组
 * @note 内置 RTC 无外部通信引脚, 返回 pin_count = 0 的空映射组
 */
const sv_bsp_rtc_pin_map_t *sv_bsp_rtc_cfg_get_internal_pin_map(void)
{
    return &s_rtc_internal_pin_map;
}

/**
 * @brief 获取外置 RTC 引脚映射组
 */
const sv_bsp_rtc_pin_map_t *sv_bsp_rtc_cfg_get_external_pin_map(void)
{
    return &s_rtc_external_pin_map;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */
/* 无 */
