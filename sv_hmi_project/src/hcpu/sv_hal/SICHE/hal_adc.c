/**
 * @file hal_adc.c
 * @brief ADC硬件抽象层实现
 * @date 2026-03-20
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
 #include "common_log.h"
#include "hal_adc.h"
#include "hal_gpio.h"
#include "common_typedefs.h"
#include "sever_common_adc.h"
#include "sv_bsp_common_cfg.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <rtthread.h>


/* ======================================================================
 * 思澈 SF32LB58X 平台实现 - 基于RT-Thread ADC设备驱动
 * ====================================================================== */

#include <rtthread.h>
#include <rtdevice.h>

/* ======================================================================
 * 内部类型定义 (Internal Type Definitions)
 * ====================================================================== */

/**
 * @brief ADC通道硬件资源描述 (SICHE: RT-Thread ADC设备)
 * @note 数组下标=统一物理通道号 (0~15), O(1)直接索引
 */
typedef struct {
    const char      *dev_name;           /* RT-Thread设备名称 */
    sv_uint8_t       physical_ch_in_dev; /* 设备内物理通道号 (0~7) */
    rt_device_t      dev;               /* 设备句柄 (init时填充) */
    sv_bool_t        inited;             /* 该通道是否已使能 */
} sv_hal_adc_resource_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/**
 * @brief ADC硬件资源表 (SICHE: 仅 bat1/GPADC1 可用)
 * @note 8条记录, 数组下标=统一物理通道号 (0~7)
 *       physical_ch 0~7 → bat1 (GPADC1), 通道 0~7
 */
static sv_hal_adc_resource_t s_adc_resource[SV_HAL_ADC_CHANNEL_MAX] = {
    { .dev_name = "bat1",  .physical_ch_in_dev = 0 },
    { .dev_name = "bat1",  .physical_ch_in_dev = 1 },
    { .dev_name = "bat1",  .physical_ch_in_dev = 2 },
    { .dev_name = "bat1",  .physical_ch_in_dev = 3 },
    { .dev_name = "bat1",  .physical_ch_in_dev = 4 },
    { .dev_name = "bat1",  .physical_ch_in_dev = 5 },
    { .dev_name = "bat1",  .physical_ch_in_dev = 6 },
    { .dev_name = "bat1",  .physical_ch_in_dev = 7 },
};

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 初始化ADC模块（思澈平台）
 * @retval SV_ADC_OK 成功
 * @details 复位模块内部资源表状态, 应在通道初始化前调用一次;
 *          思澈平台ADC设备句柄在通道初始化时按需打开,
 *          ADC时钟由RT-Thread ADC驱动内部管理
 */
sv_adc_err_t hal_adc_init(void)
{
    sv_uint8_t i;

    /* 复位资源表软状态 (设备句柄按需在通道初始化时打开) */
    for (i = 0U; i < SV_HAL_ADC_CHANNEL_MAX; i++) {
        s_adc_resource[i].dev    = RT_NULL;
        s_adc_resource[i].inited = SV_FALSE;
    }

    SV_LOG_INFO("[HAL ADC] module init OK, channel_max=%d", SV_HAL_ADC_CHANNEL_MAX);
    return SV_ADC_OK;
}

/**
 * @brief 配置并使能单个ADC通道（思澈平台）
 * @param[in] cfg ADC单通道配置参数指针
 * @retval SV_ADC_OK 成功
 * @retval SV_ADC_ERROR_PARAM 参数错误
 * @retval SV_ADC_ERROR_HARDWARE 硬件错误
 * @details 通过统一物理通道号 O(1) 直接索引资源表, 查找设备并使能通道
 */
sv_adc_err_t hal_adc_channel_init(const sv_hal_adc_config_t *cfg)
{
    sv_hal_adc_resource_t *res;

    if (cfg == NULL) return SV_ADC_ERROR_PARAM;
    if (cfg->physical_ch >= SV_HAL_ADC_CHANNEL_MAX) return SV_ADC_ERROR_PARAM;

    res = &s_adc_resource[cfg->physical_ch];

    /* 配置引脚为模拟输入 (暂屏蔽，pinmux由board初始化完成) */
    /* HAL_PIN_Set_Analog(cfg->gpio_pin, 1); */

    /* 首次打开该设备句柄 */
    if (res->dev == RT_NULL) {
        res->dev = rt_device_find(res->dev_name);
        if (res->dev == RT_NULL) {
            SV_LOG_INFO("[HAL ADC] device '%s' not found", res->dev_name);
            return SV_ADC_ERROR_HARDWARE;
        }
    }

    /* 使能通道 */
    rt_adc_enable((rt_adc_device_t)res->dev, res->physical_ch_in_dev);

    res->inited = SV_TRUE;
    SV_LOG_INFO("[HAL ADC] Init OK, logical=%d physical_ch=%d dev=%s dev_ch=%d",
                cfg->logical_channel, cfg->physical_ch,
                res->dev_name, res->physical_ch_in_dev);
    return SV_ADC_OK;
}

/**
 * @brief 反初始化ADC模块（思澈平台）
 * @param[in] physical_ch 统一物理通道号 (0~15)
 * @retval SV_ADC_OK 成功
 * @retval SV_ADC_ERROR_PARAM 参数错误
 * @details O(1)直接索引资源表, 只禁用对应通道
 */
sv_adc_err_t hal_adc_deinit(sv_uint8_t physical_ch)
{
    sv_hal_adc_resource_t *res;

    if (physical_ch >= SV_HAL_ADC_CHANNEL_MAX) {
        return SV_ADC_ERROR_PARAM;
    }

    res = &s_adc_resource[physical_ch];

    if (res->dev == RT_NULL || !res->inited) {
        return SV_ADC_OK;
    }

    /* 禁用该通道 */
    rt_adc_disable((rt_adc_device_t)res->dev, res->physical_ch_in_dev);

    res->inited = SV_FALSE;
    return SV_ADC_OK;
}

/**
 * @brief 启动ADC指定通道采样（思澈平台）
 * @param[in] physical_ch 统一物理通道号 (0~15)
 * @retval SV_ADC_OK 成功
 */
sv_adc_err_t hal_adc_start(sv_uint8_t physical_ch)
{
    (void)physical_ch;
    return SV_ADC_OK;
}

/**
 * @brief 停止ADC指定通道采样（思澈平台）
 * @param[in] physical_ch 统一物理通道号 (0~15)
 * @retval SV_ADC_OK 成功
 */
sv_adc_err_t hal_adc_stop(sv_uint8_t physical_ch)
{
    (void)physical_ch;
    return SV_ADC_OK;
}

/**
 * @brief 获取ADC转换值（思澈平台）
 * @param[in] physical_ch 统一物理通道号 (0~15), O(1)直接索引资源表
 * @param[out] value ADC转换值指针
 * @retval SV_TRUE 成功
 * @retval SV_ADC_ERROR_NOT_INITIALIZED 未初始化
 * @retval SV_ADC_ERROR_PARAM 参数错误
 * @details 通过统一物理通道号直接O(1)定位设备资源后读取
 */
sv_adc_err_t hal_adc_get_value(sv_uint8_t physical_ch, sv_uint32_t *value)
{
    sv_hal_adc_resource_t *res;

    if (value == NULL) return SV_ADC_ERROR_PARAM;
    if (physical_ch >= SV_HAL_ADC_CHANNEL_MAX) return SV_ADC_ERROR_PARAM;

    res = &s_adc_resource[physical_ch];

    if (res->dev == RT_NULL || !res->inited)
        return SV_ADC_ERROR_NOT_INITIALIZED;

    *value = rt_adc_read((rt_adc_device_t)res->dev, res->physical_ch_in_dev);
    SV_LOG_INFO("[HAL_ADC] get_value: physical_ch=%d, value=%d (voltage=%d.%d mV)",
                physical_ch, *value, *value / 10, *value % 10);
    return SV_ADC_OK;
}


