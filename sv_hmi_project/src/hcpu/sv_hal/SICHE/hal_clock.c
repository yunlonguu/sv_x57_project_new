/**
 * @file hal_clock.c
 * @brief 时钟硬件抽象层实现 (SICHE/SF32LB58X)
 * @date 2026-09-23
 * @note 底层依赖 SDK: HAL_RCC_EnableModule / HAL_RCC_DisableModule /
 *       HAL_RCC_IsModuleEnabled / HAL_RCC_ResetModule + RCC_MOD_*
 * @note 本文件提供外设→SDK 时钟模块映射表与接口骨架, 核心功能待实现 (TODO)
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "hal_clock.h"
#include "common_typedefs.h"
#include "common_clock.h"
#include "common_log.h"
#include "bf0_hal.h"
#include "bf0_hal_rcc.h"

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** @brief 外设时钟映射表条目数 */
#define SV_HAL_CLOCK_MODULE_MAP_SIZE    \
    (sizeof(s_clock_module_map) / sizeof(s_clock_module_map[0]))

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief 外设枚举与 SDK 时钟模块的映射表项
 * @note  RCC_MOD_INVALID 表示该外设在芯片上无独立时钟门控
 */
typedef struct {
    sv_clock_periph_t   periph;     /* 逻辑外设枚举 (common_clock.h)   */
    RCC_MODULE_TYPE     module;     /* SDK 时钟模块 (RCC_MOD_*)        */
} sv_hal_clock_module_t;

/* ======================================================================
 * 静态变量 (Static Variables)
 * ====================================================================== */

/** @brief 外设→SDK 时钟模块映射表 (与 sv_clock_periph_t 一一对应) */
static const sv_hal_clock_module_t s_clock_module_map[] = {
#if !defined(SV_BSP_SOC_SF32LB58X)
    /* 57x: 仅保留通用时钟门控条目 (58x 专有模块在下方 #else 分支) */
    { .periph = SV_CLOCK_PERIPH_DMAC1,      .module = RCC_MOD_DMAC1      },
    { .periph = SV_CLOCK_PERIPH_DMAC2,      .module = RCC_MOD_DMAC2      },
    { .periph = SV_CLOCK_PERIPH_GPIO1,      .module = RCC_MOD_GPIO1      },
    { .periph = SV_CLOCK_PERIPH_GPIO2,      .module = RCC_MOD_GPIO2      },
    { .periph = SV_CLOCK_PERIPH_USART1,     .module = RCC_MOD_INVALID    }, /* 57x 无 USART1 */
    { .periph = SV_CLOCK_PERIPH_USART2,     .module = RCC_MOD_USART2     },
    { .periph = SV_CLOCK_PERIPH_USART3,     .module = RCC_MOD_USART3     },
    { .periph = SV_CLOCK_PERIPH_USART4,     .module = RCC_MOD_USART4     },
    { .periph = SV_CLOCK_PERIPH_AES,        .module = RCC_MOD_AES        },
    { .periph = SV_CLOCK_PERIPH_CRC1,       .module = RCC_MOD_CRC1       },
    { .periph = SV_CLOCK_PERIPH_CRC2,       .module = RCC_MOD_CRC2       },
    { .periph = SV_CLOCK_PERIPH_TRNG,       .module = RCC_MOD_TRNG       },
    { .periph = SV_CLOCK_PERIPH_RTC,        .module = RCC_MOD_INVALID    },
#else
    /* ---------- 58x 系统与内核 ---------- */
    { .periph = SV_CLOCK_PERIPH_DMAC1,      .module = RCC_MOD_DMAC1      },
    { .periph = SV_CLOCK_PERIPH_DMAC2,      .module = RCC_MOD_DMAC2      },
    { .periph = SV_CLOCK_PERIPH_DMAC3,      .module = RCC_MOD_DMAC3      },
    { .periph = SV_CLOCK_PERIPH_EXTDMA,     .module = RCC_MOD_EXTDMA     },
    { .periph = SV_CLOCK_PERIPH_MAILBOX1,   .module = RCC_MOD_MAILBOX1   },
    { .periph = SV_CLOCK_PERIPH_MAILBOX2,   .module = RCC_MOD_MAILBOX2   },
    { .periph = SV_CLOCK_PERIPH_SYSCFG1,    .module = RCC_MOD_SYSCFG1    },
    { .periph = SV_CLOCK_PERIPH_SYSCFG2,    .module = RCC_MOD_SYSCFG2    },
    { .periph = SV_CLOCK_PERIPH_PATCH,      .module = RCC_MOD_PATCH      },
    { .periph = SV_CLOCK_PERIPH_EPIC,       .module = RCC_MOD_EPIC       },
    { .periph = SV_CLOCK_PERIPH_ACPU,       .module = RCC_MOD_ACPU       },
    { .periph = SV_CLOCK_PERIPH_BUSMON1,    .module = RCC_MOD_BUSMON1    },
    { .periph = SV_CLOCK_PERIPH_BUSMON2,    .module = RCC_MOD_BUSMON2    },
    { .periph = SV_CLOCK_PERIPH_BUSMON3,    .module = RCC_MOD_BUSMON3    },
    { .periph = SV_CLOCK_PERIPH_PTC1,       .module = RCC_MOD_PTC1       },
    { .periph = SV_CLOCK_PERIPH_PTC2,       .module = RCC_MOD_PTC2       },

    /* ---------- 引脚与 GPIO ---------- */
    { .periph = SV_CLOCK_PERIPH_PINMUX1,    .module = RCC_MOD_PINMUX1    },
    { .periph = SV_CLOCK_PERIPH_PINMUX2,    .module = RCC_MOD_PINMUX2    },
    { .periph = SV_CLOCK_PERIPH_GPIO1,      .module = RCC_MOD_GPIO1      },
    { .periph = SV_CLOCK_PERIPH_GPIO2,      .module = RCC_MOD_GPIO2      },

    /* ---------- 串口与总线 ---------- */
    { .periph = SV_CLOCK_PERIPH_USART1,     .module = RCC_MOD_USART1     },
    { .periph = SV_CLOCK_PERIPH_USART2,     .module = RCC_MOD_USART2     },
    { .periph = SV_CLOCK_PERIPH_USART3,     .module = RCC_MOD_USART3     },
    { .periph = SV_CLOCK_PERIPH_USART4,     .module = RCC_MOD_USART4     },
    { .periph = SV_CLOCK_PERIPH_USART5,     .module = RCC_MOD_USART5     },
    { .periph = SV_CLOCK_PERIPH_USART6,     .module = RCC_MOD_USART6     },
    { .periph = SV_CLOCK_PERIPH_SPI1,       .module = RCC_MOD_SPI1       },
    { .periph = SV_CLOCK_PERIPH_SPI2,       .module = RCC_MOD_SPI2       },
    { .periph = SV_CLOCK_PERIPH_SPI3,       .module = RCC_MOD_SPI3       },
    { .periph = SV_CLOCK_PERIPH_SPI4,       .module = RCC_MOD_SPI4       },
    { .periph = SV_CLOCK_PERIPH_I2C1,       .module = RCC_MOD_I2C1       },
    { .periph = SV_CLOCK_PERIPH_I2C2,       .module = RCC_MOD_I2C2       },
    { .periph = SV_CLOCK_PERIPH_I2C3,       .module = RCC_MOD_I2C3       },
    { .periph = SV_CLOCK_PERIPH_I2C4,       .module = RCC_MOD_I2C4       },
    { .periph = SV_CLOCK_PERIPH_I2C5,       .module = RCC_MOD_I2C5       },
    { .periph = SV_CLOCK_PERIPH_I2C6,       .module = RCC_MOD_I2C6       },
    { .periph = SV_CLOCK_PERIPH_I2C7,       .module = RCC_MOD_I2C7       },
    { .periph = SV_CLOCK_PERIPH_CAN1,       .module = RCC_MOD_CAN1       },
    { .periph = SV_CLOCK_PERIPH_CAN2,       .module = RCC_MOD_CAN2       },
    { .periph = SV_CLOCK_PERIPH_USBC,       .module = RCC_MOD_USBC       },

    /* ---------- 定时器 ---------- */
    { .periph = SV_CLOCK_PERIPH_GPTIM1,     .module = RCC_MOD_GPTIM1     },
    { .periph = SV_CLOCK_PERIPH_GPTIM2,     .module = RCC_MOD_GPTIM2     },
    { .periph = SV_CLOCK_PERIPH_GPTIM3,     .module = RCC_MOD_GPTIM3     },
    { .periph = SV_CLOCK_PERIPH_GPTIM4,     .module = RCC_MOD_GPTIM4     },
    { .periph = SV_CLOCK_PERIPH_GPTIM5,     .module = RCC_MOD_GPTIM5     },
    { .periph = SV_CLOCK_PERIPH_ATIM1,      .module = RCC_MOD_ATIM1      },
    { .periph = SV_CLOCK_PERIPH_ATIM2,      .module = RCC_MOD_ATIM2      },
    { .periph = SV_CLOCK_PERIPH_BTIM1,      .module = RCC_MOD_BTIM1      },
    { .periph = SV_CLOCK_PERIPH_BTIM2,      .module = RCC_MOD_BTIM2      },
    { .periph = SV_CLOCK_PERIPH_BTIM3,      .module = RCC_MOD_BTIM3      },
    { .periph = SV_CLOCK_PERIPH_BTIM4,      .module = RCC_MOD_BTIM4      },

    /* ---------- 模拟 ---------- */
    { .periph = SV_CLOCK_PERIPH_GPADC,      .module = RCC_MOD_GPADC      },
    { .periph = SV_CLOCK_PERIPH_SDADC,      .module = RCC_MOD_SDADC      },
    { .periph = SV_CLOCK_PERIPH_TSEN,       .module = RCC_MOD_TSEN       },
    { .periph = SV_CLOCK_PERIPH_LPCOMP,     .module = RCC_MOD_LPCOMP     },

    /* ---------- 显示与图像 ---------- */
    { .periph = SV_CLOCK_PERIPH_LCDC1,      .module = RCC_MOD_LCDC1      },
    { .periph = SV_CLOCK_PERIPH_LCDC2,      .module = RCC_MOD_LCDC2      },
    { .periph = SV_CLOCK_PERIPH_DSI,        .module = RCC_MOD_DSI        },
    { .periph = SV_CLOCK_PERIPH_DSIPHY,     .module = RCC_MOD_DSIPHY     },
    { .periph = SV_CLOCK_PERIPH_DSIHOST,    .module = RCC_MOD_DSIHOST    },
    { .periph = SV_CLOCK_PERIPH_GPU,        .module = RCC_MOD_GPU        },
    { .periph = SV_CLOCK_PERIPH_JPEGD,      .module = RCC_MOD_JPEGD      },
    { .periph = SV_CLOCK_PERIPH_JDEC,       .module = RCC_MOD_JDEC       },
    { .periph = SV_CLOCK_PERIPH_JENC,       .module = RCC_MOD_JENC       },
    { .periph = SV_CLOCK_PERIPH_DCMI,       .module = RCC_MOD_DCMI       },

    /* ---------- 存储与外设接口 ---------- */
    { .periph = SV_CLOCK_PERIPH_SDMMC1,     .module = RCC_MOD_SDMMC1     },
    { .periph = SV_CLOCK_PERIPH_SDMMC2,     .module = RCC_MOD_SDMMC2     },
    { .periph = SV_CLOCK_PERIPH_MPI1,       .module = RCC_MOD_MPI1       },
    { .periph = SV_CLOCK_PERIPH_MPI2,       .module = RCC_MOD_MPI2       },
    { .periph = SV_CLOCK_PERIPH_MPI3,       .module = RCC_MOD_MPI3       },
    { .periph = SV_CLOCK_PERIPH_MPI4,       .module = RCC_MOD_MPI4       },
    { .periph = SV_CLOCK_PERIPH_MPI5,       .module = RCC_MOD_MPI5       },
    { .periph = SV_CLOCK_PERIPH_EFUSEC,     .module = RCC_MOD_EFUSEC     },

    /* ---------- 音频 ---------- */
    { .periph = SV_CLOCK_PERIPH_I2S1,       .module = RCC_MOD_I2S1       },
    { .periph = SV_CLOCK_PERIPH_I2S2,       .module = RCC_MOD_I2S2       },
    { .periph = SV_CLOCK_PERIPH_I2S3,       .module = RCC_MOD_I2S3       },
    { .periph = SV_CLOCK_PERIPH_PDM1,       .module = RCC_MOD_PDM1       },
    { .periph = SV_CLOCK_PERIPH_PDM2,       .module = RCC_MOD_PDM2       },
    { .periph = SV_CLOCK_PERIPH_AUDCODEC,   .module = RCC_MOD_AUDCODEC   },
    { .periph = SV_CLOCK_PERIPH_AUDCODEC_HP,.module = RCC_MOD_AUDCODEC_HP},
    { .periph = SV_CLOCK_PERIPH_AUDCODEC_LP,.module = RCC_MOD_AUDCODEC_LP},
    { .periph = SV_CLOCK_PERIPH_AUDPRC,     .module = RCC_MOD_AUDPRC     },

    /* ---------- 无线 ---------- */
    { .periph = SV_CLOCK_PERIPH_MAC,        .module = RCC_MOD_MAC        },
    { .periph = SV_CLOCK_PERIPH_PHY,        .module = RCC_MOD_PHY        },
    { .periph = SV_CLOCK_PERIPH_RFC,        .module = RCC_MOD_RFC        },

    /* ---------- 安全与算法加速 ---------- */
    { .periph = SV_CLOCK_PERIPH_AES,        .module = RCC_MOD_AES        },
    { .periph = SV_CLOCK_PERIPH_CRC1,       .module = RCC_MOD_CRC1       },
    { .periph = SV_CLOCK_PERIPH_CRC2,       .module = RCC_MOD_CRC2       },
    { .periph = SV_CLOCK_PERIPH_TRNG,       .module = RCC_MOD_TRNG       },
    { .periph = SV_CLOCK_PERIPH_SECU1,      .module = RCC_MOD_SECU1      },
    { .periph = SV_CLOCK_PERIPH_SECU2,      .module = RCC_MOD_SECU2      },
    { .periph = SV_CLOCK_PERIPH_SCI,        .module = RCC_MOD_SCI        },
    { .periph = SV_CLOCK_PERIPH_EZIP,       .module = RCC_MOD_EZIP       },
#if defined(SV_BSP_SOC_SF32LB58X)
    /* FFT/FACC/NNACC 为 58x 专有加速模块, 57x 无对应 RCC_MOD */
    { .periph = SV_CLOCK_PERIPH_FFT1,       .module = RCC_MOD_FFT1       },
    { .periph = SV_CLOCK_PERIPH_FFT2,       .module = RCC_MOD_FFT2       },
    { .periph = SV_CLOCK_PERIPH_FACC1,      .module = RCC_MOD_FACC1      },
    { .periph = SV_CLOCK_PERIPH_FACC2,      .module = RCC_MOD_FACC2      },
    { .periph = SV_CLOCK_PERIPH_NNACC1,     .module = RCC_MOD_NNACC1     },
    { .periph = SV_CLOCK_PERIPH_NNACC2,     .module = RCC_MOD_NNACC2     },
#endif

    /* ---------- 无独立时钟门控 (保留占位) ---------- */
    { .periph = SV_CLOCK_PERIPH_RTC,        .module = RCC_MOD_INVALID    },
#endif /* SV_BSP_SOC_SF32LB58X */
};

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */

/**
 * @brief 根据逻辑外设枚举查找对应的 SDK 时钟模块
 * @param[in]  periph 逻辑外设枚举
 * @param[out] module 输出 SDK 时钟模块 (不可为 NULL)
 * @return SV_CLOCK_OK:找到且有效
 * @return SV_CLOCK_ERROR_PARAM:外设号无效
 * @return SV_CLOCK_ERROR_NO_MODULE:该外设无独立时钟门控 (映射为 RCC_MOD_INVALID)
 */
static sv_clock_err_t hal_clock_find_module(sv_clock_periph_t periph,
                                            RCC_MODULE_TYPE *module)
{
    sv_uint32_t i = 0U;

    if (module == SV_NULL) {
        return SV_CLOCK_ERROR_PARAM;
    }
    if ((periph <= SV_CLOCK_PERIPH_NONE) || (periph >= SV_CLOCK_PERIPH_MAX)) {
        return SV_CLOCK_ERROR_PARAM;
    }

    for (i = 0U; i < (sv_uint32_t)SV_HAL_CLOCK_MODULE_MAP_SIZE; i++) {
        if (s_clock_module_map[i].periph == periph) {
            *module = s_clock_module_map[i].module;
            if (s_clock_module_map[i].module == RCC_MOD_INVALID) {
                return SV_CLOCK_ERROR_NO_MODULE;
            }
            return SV_CLOCK_OK;
        }
    }

    return SV_CLOCK_ERROR_PARAM;
}

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

sv_clock_err_t hal_clock_init(void)
{
    /* TODO: 待实现 - 校验映射表完整性, 置初始化标志 */
    return SV_CLOCK_ERROR;
}

sv_clock_err_t hal_clock_deinit(void)
{
    /* TODO: 待实现 - 清理模块内部状态 */
    return SV_CLOCK_ERROR;
}

sv_clock_err_t hal_clock_enable(sv_clock_periph_t periph)
{
    RCC_MODULE_TYPE module = RCC_MOD_INVALID;
    sv_clock_err_t  ret;

    /* 参数校验 + 查表获取 SDK 时钟模块 */
    ret = hal_clock_find_module(periph, &module);
    if (ret != SV_CLOCK_OK) {
        return ret;
    }

    /* TODO: 待实现 - HAL_RCC_EnableModule(module) */
    (void)module;
    return SV_CLOCK_ERROR;
}

sv_clock_err_t hal_clock_disable(sv_clock_periph_t periph)
{
    RCC_MODULE_TYPE module = RCC_MOD_INVALID;
    sv_clock_err_t  ret;

    /* 参数校验 + 查表获取 SDK 时钟模块 */
    ret = hal_clock_find_module(periph, &module);
    if (ret != SV_CLOCK_OK) {
        return ret;
    }

    /* TODO: 待实现 - HAL_RCC_DisableModule(module) */
    (void)module;
    return SV_CLOCK_ERROR;
}

sv_clock_err_t hal_clock_is_enabled(sv_clock_periph_t periph,
                                    sv_bool_t *is_enabled)
{
    RCC_MODULE_TYPE module = RCC_MOD_INVALID;
    sv_clock_err_t  ret;

    if (is_enabled == SV_NULL) {
        return SV_CLOCK_ERROR_PARAM;
    }

    /* 参数校验 + 查表获取 SDK 时钟模块 */
    ret = hal_clock_find_module(periph, &module);
    if (ret != SV_CLOCK_OK) {
        return ret;
    }

    /* TODO: 待实现 - *is_enabled = HAL_RCC_IsModuleEnabled(module) */
    (void)module;
    return SV_CLOCK_ERROR;
}

sv_clock_err_t hal_clock_set_frequency(sv_clock_periph_t periph,
                                       sv_clock_freq_t freq_hz)
{
    RCC_MODULE_TYPE module = RCC_MOD_INVALID;
    sv_clock_err_t  ret;

    if (freq_hz == 0U) {
        return SV_CLOCK_ERROR_PARAM;
    }

    /* 参数校验 + 查表获取 SDK 时钟模块 */
    ret = hal_clock_find_module(periph, &module);
    if (ret != SV_CLOCK_OK) {
        return ret;
    }

    /* TODO: 待实现 - 按外设配置分频/时钟源使实际频率为 freq_hz */
    (void)module;
    return SV_CLOCK_ERROR;
}

sv_clock_err_t hal_clock_get_frequency(sv_clock_periph_t periph,
                                       sv_clock_freq_t *freq_hz)
{
    RCC_MODULE_TYPE module = RCC_MOD_INVALID;
    sv_clock_err_t  ret;

    if (freq_hz == SV_NULL) {
        return SV_CLOCK_ERROR_PARAM;
    }

    /* 参数校验 + 查表获取 SDK 时钟模块 */
    ret = hal_clock_find_module(periph, &module);
    if (ret != SV_CLOCK_OK) {
        return ret;
    }

    /* TODO: 待实现 - 读取外设当前实际频率并写入 *freq_hz */
    (void)module;
    return SV_CLOCK_ERROR;
}

sv_clock_err_t hal_clock_reset(sv_clock_periph_t periph)
{
    RCC_MODULE_TYPE module = RCC_MOD_INVALID;
    sv_clock_err_t  ret;

    /* 参数校验 + 查表获取 SDK 时钟模块 */
    ret = hal_clock_find_module(periph, &module);
    if (ret != SV_CLOCK_OK) {
        return ret;
    }

    /* TODO: 待实现 - HAL_RCC_ResetModule(module) */
    (void)module;
    return SV_CLOCK_ERROR;
}

sv_clock_err_t hal_clock_set_source(sv_clock_periph_t periph,
                                    sv_clock_source_t source)
{
    RCC_MODULE_TYPE module = RCC_MOD_INVALID;
    sv_clock_err_t  ret;

    if (source >= SV_CLOCK_SOURCE_MAX) {
        return SV_CLOCK_ERROR_PARAM;
    }

    /* 参数校验 + 查表获取 SDK 时钟模块 */
    ret = hal_clock_find_module(periph, &module);
    if (ret != SV_CLOCK_OK) {
        return ret;
    }

    /* TODO: 待实现 - 按 SDK 接口切换外设时钟源 */
    (void)module;
    return SV_CLOCK_ERROR;
}

sv_clock_err_t hal_clock_get_source(sv_clock_periph_t periph,
                                    sv_clock_source_t *source)
{
    RCC_MODULE_TYPE module = RCC_MOD_INVALID;
    sv_clock_err_t  ret;

    if (source == SV_NULL) {
        return SV_CLOCK_ERROR_PARAM;
    }

    /* 参数校验 + 查表获取 SDK 时钟模块 */
    ret = hal_clock_find_module(periph, &module);
    if (ret != SV_CLOCK_OK) {
        return ret;
    }

    /* TODO: 待实现 - 读取外设当前时钟源并写入 *source */
    (void)module;
    return SV_CLOCK_ERROR;
}
