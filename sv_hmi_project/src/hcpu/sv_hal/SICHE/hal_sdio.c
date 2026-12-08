/**
 * @file hal_sdio.c
 * @brief SDIO 硬件抽象层实现 (SICHE/SF32LB58X)
 * @date 2026-09-23
 * @note 职责: 仅 SDIO 控制器初始化/反初始化 + 时序控制 (上电等待、枚举就绪轮询);
 *       SDIO 数据收发(CMD52/CMD53)在第三方 WiFi 库内部完成, 本层不提供读写接口
 *       GPIO(引脚复用/上下拉/电源/唤醒脚)统一由 BSP 层负责, 本层不碰 GPIO
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "hal_sdio.h"
#include "common_typedefs.h"
#include "common_log.h"
#include <string.h>
#include <rtthread.h>

/* ======================================================================
 * SDK SDIO(SDHCI) 驱动接口声明 (SDK 未导出到公共头文件, 故在此声明)
 * ======================================================================
 * 实现位置:
 *   drv_sdhci.c  : rt_hw_sdmmc_num_init / rt_hw_sdmmc_deinit
 *                  (索引 0 = SDIO1/SDMMC1, 索引 1 = SDIO2/SDMMC2; 驱动内部自行使能 RCC 时钟)
 *   mmcsd_core.c : mmcsd_get_stat (mmcsd 子系统枚举就绪标志)
 *
 * 依赖板级配置: 需开启 BSP_USING_SDIO + BSP_USING_SDMMC2,
 *   否则 drv_sdhci.c 不参与编译, 且 SDHCI 配置表为空 → 初始化直接返回 -1
 */
extern int      rt_hw_sdmmc_num_init(uint8_t sdhci_idx);
extern int      rt_hw_sdmmc_deinit(uint8_t sdhci_idx);
extern uint8_t  mmcsd_get_stat(void);

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief HAL 层 SDIO 运行状态
 */
typedef struct {
    sv_hal_sdio_channel_t     physical_channel;  /* 当前已初始化的物理通道 */
} s_hal_sdio_var_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief SDIO 通道硬件资源映射表 (下标 = 物理通道号: 0=SDIO1, 1=SDIO2) */
static sv_hal_sdio_resource_t s_sdio_resource[SV_HAL_SDIO_CHANNEL_MAX] = {
    {
        .physical_channel = SV_HAL_SDIO_CHANNEL_SDIO1,
        .sdhci_idx        = 0U,
        .ctrl_name        = "SDIO1",
    },
    {
        .physical_channel = SV_HAL_SDIO_CHANNEL_SDIO2,  /* 本板 WiFi 模组(SWT6621S) 挂 SDIO2 */
        .sdhci_idx        = 1U,
        .ctrl_name        = "SDIO2",
    },
};

static s_hal_sdio_var_t s_hal_sdio_var;

/* ======================================================================
 * 函数实现 (Function Implementations)
 * ====================================================================== */

sv_err_t hal_sdio_init(const sv_hal_sdio_config_t *cfg)
{
    sv_hal_sdio_resource_t *res;
    const uint32_t retry_max   = 50U;    /* 就绪轮询次数 */
    const uint32_t retry_delay = 100U;   /* 轮询间隔(ms); 50 × 100ms ≈ 最长 5s */
    uint32_t       i;

    if (cfg == SV_NULL) {
        return SV_ERROR_PARAM;
    }
    if (cfg->physical_channel >= SV_HAL_SDIO_CHANNEL_MAX) {
        return SV_ERROR_PARAM;
    }

    res = &s_sdio_resource[cfg->physical_channel];
    if (res->is_inited == SV_TRUE) {
        SV_LOG_INFO("[HAL_SDIO] %s already initialized\r\n", res->ctrl_name);
        return SV_OK;                   /* 幂等: 该物理通道已初始化 */
    }

    /* 时序①: 模组电源已由 BSP 层拉高, 等待其内部固件启动后再操作 SDIO */
    rt_thread_mdelay(200U);

    /* 时序②: SDIO 控制器初始化
       注: 板级一旦开启 BSP_USING_SDMMC2, SDK 的 INIT_DEVICE_EXPORT(rt_hw_sdmmc_init)
           会在启动阶段先初始化同一控制器; 而 sdhci_add_host 不支持对同一实例重复调用,
           故以 mmcsd 就绪标志判断, 已经初始化过则不再重复注册主机 */
    if (mmcsd_get_stat() == 0U) {
        if (rt_hw_sdmmc_num_init(res->sdhci_idx) != 0) {
            SV_LOG_INFO("[HAL_SDIO] %s init failed, check BSP_USING_SDIO/SDMMC2\r\n",
                        res->ctrl_name);
            return SV_ERROR;
        }
    }

    /* 时序③: 等待 mmcsd 子系统完成 SDIO 设备枚举(就绪标志由枚举线程置位) */
    for (i = 0U; i < retry_max; i++) {
        if (mmcsd_get_stat() != 0U) {
            break;
        }
        rt_thread_mdelay(retry_delay);
    }
    if (i >= retry_max) {
        SV_LOG_INFO("[HAL_SDIO] %s ready timeout\r\n", res->ctrl_name);
        (void)rt_hw_sdmmc_deinit(res->sdhci_idx);
        return SV_ERROR_TIMEOUT;
    }

    res->is_inited = SV_TRUE;
    s_hal_sdio_var.physical_channel = cfg->physical_channel;
    SV_LOG_INFO("[HAL_SDIO] %s ready\r\n", res->ctrl_name);

    return SV_OK;
}

sv_err_t hal_sdio_deinit(void)
{
    sv_hal_sdio_resource_t *res = &s_sdio_resource[s_hal_sdio_var.physical_channel];

    if (res->is_inited != SV_TRUE) {
        return SV_ERROR;                /* 未初始化 */
    }

    (void)rt_hw_sdmmc_deinit(res->sdhci_idx);   /* 释放 SDIO 控制器 */
    res->is_inited = SV_FALSE;
    (void)memset(&s_hal_sdio_var, 0, sizeof(s_hal_sdio_var));

    return SV_OK;
}

