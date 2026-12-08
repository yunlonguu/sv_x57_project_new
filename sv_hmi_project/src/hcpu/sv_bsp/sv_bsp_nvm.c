/**
 * @file sv_bsp_nvm.c
 * @brief BSP层 NVM 实现 (单一板载设备 + 统一物理地址空间 + 透明路由)
 * @date 2026-06-08
 * @note init() 按 s_bsp_nvm_default_cfg.nvm.model 初始化对应 NVM 芯片 (model==NONE 则跳过)
 * @note read/write/erase 根据 phys_addr 范围自动路由到对应设备
 * @note 全部设备成功才标记 initialized, 任一失败逆序清理当前模块内部资源
 */

#include "sv_bsp_nvm.h"
#include "sv_bsp_nvm_cfg.h"
#include "hal_ext_nvm.h"
#include "hal_gpio.h"
#include "hal_i2c.h"
#include "sv_lib_at24c08.h"
#include "sv_lib_at24c16.h"
#include "common_log.h"
#include <string.h>

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief BSP层NVM配置信息结构体 (按设备槽位记录运行时状态)
 * @note 数组下标即设备类型: SV_NVM_TYPE_ONBOARD / SV_NVM_TYPE_EXT
 */
typedef struct {
    sv_bool_t       in_use;         /* 此槽位是否已激活            */
    sv_nvm_model_t  model;          /* 设备型号                    */
    sv_uint32_t     phys_base;      /* 统一物理空间中的基地址       */
    sv_uint32_t     total_size;     /* 设备容量(字节)              */
} sv_bsp_nvm_config_info_t;

/**
 * @brief 地址路由查找结果
 */
typedef struct {
    sv_nvm_type_t type;         /* 命中的设备类型 (is_found==SV_TRUE 时有效)     */
    sv_bool_t     is_found;     /* 地址是否命中有效设备                         */
    sv_uint32_t   actual_addr;  /* 设备内实际偏移地址 (is_found==SV_TRUE 时有效) */
} sv_bsp_nvm_route_result_t;

/* ======================================================================
 * ╔═══════════════════════════════════════════════════════════════════╗
 * ║ 通用NVM 板级默认配置 (板载 NVM + 扩展NVM)                          ║
 * ╚═══════════════════════════════════════════════════════════════════╝
 * ====================================================================== */

/**
 * @brief BSP层NVM板级默认配置 (板载型号/容量/通信方式由板级宏决定, 供上层获取默认值)
 */
static const sv_bsp_nvm_default_cfg_t s_bsp_nvm_default_cfg = {
    .nvm = {
        /* comm 为标签: 只初始化它指定的总线成员, 其余成员(共用体)按位为0;
         * 当前板级为 I2C, 故 uart/spi 成员未初始化(comm 切到它们时再补) */
        .total_size = SV_NVM_DEFAULT_TOTAL_SIZE_CFG,          /* NVM 总容量(字节), 默认 1KB(AT24C08) */
        .page_size  = SV_NVM_DEFAULT_PAGE_SIZE_CFG,           /* NVM 物理页大小(字节): AT24C08/AT24C16 均为 16B */
        .model      = SV_NVM_DEFAULT_MODEL_CFG,               /* 板载 NVM 芯片型号 (AT24C08/AT24C16) */
        .nvm_type   = SV_NVM_DEFAULT_TYPE_CFG,                /* NVM 类型 (板载/扩展)                  */
        .comm       = SV_NVM_DEFAULT_COMM_CFG,                /* 通信方式: 决定 bus_cfg 生效成员       */
        .bus_cfg    = {
            .i2c = {
                .physical_channel = (sv_hal_i2c_channel_t)SV_NVM_DEFAULT_COMM_CHANNEL_CFG, /* I2C 物理通道号 (→"i2cX") */
                .speed_mode = SV_NVM_DEFAULT_I2C_SPEED_CFG,   /* I2C 速率模式 (100k/400k/1M)           */
                .addressing = SV_NVM_DEFAULT_I2C_ADDR_MODE_CFG,   /* I2C 寻址模式 (7位/10位)               */
                .timeout_ms = SV_NVM_DEFAULT_I2C_TIMEOUT_CFG,   /* I2C 传输超时(ms)                      */
            },
        },
    },
    .ext_nvm = {
        .total_size = SV_NVM_EXT_NVM_TOTAL_SIZE_CFG,          /* 扩展NVM 总容量(256KB) */
        .page_size  = SV_NVM_EXT_NVM_PAGE_SIZE_CFG,           /* 扩展NVM 页大小(256B)  */
    },
};
/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

static sv_bool_t      s_bsp_nvm_initialized = SV_FALSE;  /* BSP 初始化标记          */
/** @brief NVM配置信息数组 (下标即设备类型 SV_NVM_TYPE_*) */
static sv_bsp_nvm_config_info_t s_nvm_config_info[SV_BSP_NVM_MAX_DEVICES];
static sv_uint8_t     s_device_count = 0U;               /* 已激活设备个数          */

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

static sv_nvm_err_t sv_bsp_nvm_ext_nvm_init(void);
static sv_nvm_err_t sv_bsp_nvm_ext_nvm_deinit(void);
static sv_bsp_nvm_route_result_t sv_bsp_nvm_find_device( sv_uint32_t phys_addr, sv_uint32_t len);

/* ======================================================================
 * 公共函数实现 (Public Functions)
 * ====================================================================== */

/**
 * @brief BSP层NVM初始化
 * @return SV_NVM_OK=成功, 负值=失败
 * @note 板载型号由 s_bsp_nvm_default_cfg.nvm.model 决定, 不对外开放
 *       内部: 优先初始化 扩展NVM (内存超 EEPROM 时自动路由)
 *       再根据 s_bsp_nvm_default_cfg.nvm.model 初始化对应 NVM, 任一失败逆序清理模块内部资源
 */
sv_nvm_err_t sv_bsp_nvm_init(void)
{
    sv_nvm_err_t rtnCode  = SV_NVM_OK;
    sv_uint32_t physBase = 0U;

    /* 1. 检查是否已初始化 */
    if (s_bsp_nvm_initialized == SV_TRUE) {
        return SV_NVM_OK;
    }

    /* 2. 重置运行状态 */
    s_device_count = 0U;
    (void)memset(s_nvm_config_info, 0, sizeof(s_nvm_config_info));

    /* 3. 通信方式验证 + 根据板载型号初始化 NVM 外设 (EEPROM 占低地址, 从 0 起始) */
    if (s_bsp_nvm_default_cfg.nvm.model < SV_NVM_MODEL_NONE) {
        if (s_bsp_nvm_default_cfg.nvm.comm == SV_NVM_COMM_I2C) {
            /* I2C NVM: 初始化时钟和引脚 (通道由 s_bsp_nvm_default_cfg.nvm 控制) */
            {
                sv_uint8_t                i;
                const sv_bsp_nvm_pin_map_t *pin_map;
                sv_hal_gpio_config_t        gpio_cfg;

                /* 4.1 时钟初始化: 由 hal_i2c_channel_init 内部处理, 无需单独调用 */

                /* 4.2 引脚初始化 (遍历引脚映射表) */
                pin_map = sv_bsp_nvm_cfg_get_pin_map();
                for (i = 0U; i < pin_map->pin_count; i++) {
                    if (pin_map->pins[i].pin == 0U) {
                        continue;                                       /* 跳过未配置引脚 */
                    }
                    (void)memset(&gpio_cfg, 0, sizeof(gpio_cfg));
                    gpio_cfg.gpio_pin            = pin_map->pins[i].pin;
                    gpio_cfg.gpio_mode           = SV_GPIO_MODE_ALTERNATE;
                    gpio_cfg.gpio_alternate_func = pin_map->pins[i].alt_func;
                    gpio_cfg.gpio_pull           = pin_map->pins[i].pull;
                    gpio_cfg.gpio_out_type       = SV_GPIO_OUT_TYPE_OD;
                    if (hal_gpio_init(&gpio_cfg) != SV_OK) {
                        (void)sv_bsp_nvm_deinit();
                        return SV_NVM_ERROR_HARDWARE;
                    }
                }
            }

            /* 4.3 I2C 总线初始化 (EEPROM 库不再初始化外设, 由 BSP 负责) */
            if (hal_i2c_channel_init(&s_bsp_nvm_default_cfg.nvm.bus_cfg.i2c) != SV_I2C_OK) {
                (void)sv_bsp_nvm_deinit();
                return SV_NVM_ERROR_HARDWARE;
            }

            /* I2C NVM: 判断具体型号, 直接使用静态配置 */
            switch (s_bsp_nvm_default_cfg.nvm.model) {
            case SV_NVM_MODEL_AT24C08:
                {
                    /* 单实例库: 一片 EEPROM 一套配置 */
                    sv_at24c08_init_cfg_t at24c08_cfg;

                    (void)memset(&at24c08_cfg, 0, sizeof(at24c08_cfg));
                    at24c08_cfg.write_fn         = hal_i2c_write;
                    at24c08_cfg.read_fn          = hal_i2c_read;
                    at24c08_cfg.dev_addr         = (sv_uint8_t)SV_NVM_DEFAULT_DEV_ADDR_CFG;
                    at24c08_cfg.physical_channel =
                        s_bsp_nvm_default_cfg.nvm.bus_cfg.i2c.physical_channel;

                    rtnCode = (sv_nvm_err_t)sv_lib_at24c08_init(&at24c08_cfg);
                }
                if (rtnCode != SV_OK) {
                    (void)sv_bsp_nvm_deinit();
                    return SV_NVM_ERROR_HARDWARE;
                }
                s_nvm_config_info[SV_NVM_TYPE_ONBOARD].in_use     = SV_TRUE;
                s_nvm_config_info[SV_NVM_TYPE_ONBOARD].model      = SV_NVM_MODEL_AT24C08;
                s_nvm_config_info[SV_NVM_TYPE_ONBOARD].phys_base  = physBase;
                s_nvm_config_info[SV_NVM_TYPE_ONBOARD].total_size = BSP_NVM_AT24C08_TOTAL_SIZE;
                physBase += BSP_NVM_AT24C08_TOTAL_SIZE;
                s_device_count++;
                break;

            case SV_NVM_MODEL_AT24C16:
                {
                    /* 单实例库: 一片 EEPROM 一套配置 */
                    sv_at24c16_init_cfg_t at24c16_cfg;

                    (void)memset(&at24c16_cfg, 0, sizeof(at24c16_cfg));
                    at24c16_cfg.write_fn         = hal_i2c_write;
                    at24c16_cfg.read_fn          = hal_i2c_read;
                    at24c16_cfg.dev_addr         = (sv_uint8_t)SV_NVM_DEFAULT_DEV_ADDR_CFG;
                    at24c16_cfg.physical_channel =
                        s_bsp_nvm_default_cfg.nvm.bus_cfg.i2c.physical_channel;

                    rtnCode = (sv_nvm_err_t)sv_lib_at24c16_init(&at24c16_cfg);
                }
                if (rtnCode != SV_OK) {
                    (void)sv_bsp_nvm_deinit();
                    return SV_NVM_ERROR_HARDWARE;
                }
                s_nvm_config_info[SV_NVM_TYPE_ONBOARD].in_use     = SV_TRUE;
                s_nvm_config_info[SV_NVM_TYPE_ONBOARD].model      = SV_NVM_MODEL_AT24C16;
                s_nvm_config_info[SV_NVM_TYPE_ONBOARD].phys_base  = physBase;
                s_nvm_config_info[SV_NVM_TYPE_ONBOARD].total_size = BSP_NVM_AT24C16_TOTAL_SIZE;
                physBase += BSP_NVM_AT24C16_TOTAL_SIZE;
                s_device_count++;
                break;

            case SV_NVM_MODEL_NONE:
            default:
                /* 不初始化任何 NVM */
                break;
            }
        } else if (s_bsp_nvm_default_cfg.nvm.comm == SV_NVM_COMM_SPI) {
            /* TODO: SPI Flash (W25Qxx 等) 型号待添加 */
            return SV_NVM_ERROR_NOT_SUPPORTED;
        } else {
            /* UART 或其他未实现通信方式 */
            return SV_NVM_ERROR_NOT_SUPPORTED;
        }
    }

    /* 4. 初始化 MCU 扩展NVM (内存超 EEPROM 时自动路由, 占高地址) */
    rtnCode = sv_bsp_nvm_ext_nvm_init();
    if (rtnCode != SV_NVM_OK) {
        (void)sv_bsp_nvm_deinit();
        return rtnCode;
    }

    /* 注册 扩展NVM 设备 (phys_base 在 EEPROM 之后, 占高地址) */
    s_nvm_config_info[SV_NVM_TYPE_EXT].in_use     = SV_TRUE;
    s_nvm_config_info[SV_NVM_TYPE_EXT].model      = SV_NVM_MODEL_NONE;  /* 扩展NVM 不参与芯片型号枚举 */
    s_nvm_config_info[SV_NVM_TYPE_EXT].phys_base  = physBase;
    s_nvm_config_info[SV_NVM_TYPE_EXT].total_size = s_bsp_nvm_default_cfg.ext_nvm.total_size;
    physBase += s_bsp_nvm_default_cfg.ext_nvm.total_size;
    s_device_count++;

    /* 5. 标记初始化完成 */
    s_bsp_nvm_initialized = SV_TRUE;
    return SV_NVM_OK;
}

/**
 * @brief BSP层NVM反初始化
 * @return SV_NVM_OK:成功
 * @note 逆序清理: 先反初始化 NVM 设备, 再反初始化 扩展NVM
 */
sv_nvm_err_t sv_bsp_nvm_deinit(void)
{
    sv_uint8_t i;

    if (s_bsp_nvm_initialized == SV_FALSE) {
        return SV_NVM_OK;
    }

    /* 1. 逆序遍历设备注册表, 反初始化 NVM 设备 */
    for (i = s_device_count; i > 0U; i--) {
        sv_uint8_t idx = i - 1U;
        if (s_nvm_config_info[idx].in_use == SV_TRUE) {
            switch (s_nvm_config_info[idx].model) {
            case SV_NVM_MODEL_AT24C08:
                /* 仅清理库内上下文; I2C 总线保持使能 (可能被其它模块共用) */
                (void)sv_lib_at24c08_deinit();
                break;
            case SV_NVM_MODEL_AT24C16:
                /* 仅清理库内上下文; I2C 总线保持使能 (可能被其它模块共用) */
                (void)sv_lib_at24c16_deinit();
                break;
            default:
                break;
            }
        }
    }

    /* 2. 反初始化 扩展NVM */
    (void)sv_bsp_nvm_ext_nvm_deinit();

    /* 3. 重置运行状态 */
    s_device_count        = 0U;
    s_bsp_nvm_initialized = SV_FALSE;
    (void)memset(s_nvm_config_info, 0, sizeof(s_nvm_config_info));

    return SV_NVM_OK;
}

/**
 * @brief 初始化 MCU 扩展NVM (引脚 → 时钟 → 外设)
 * @return SV_NVM_OK:成功, 负值:失败
 * @note 此函数仅供本文件内部使用
 * @note 步骤: ① 获取扩展NVM 引脚映射 → ② 配置GPIO复用功能 →
 *             ③ 配置时钟 → ④ 调用 HAL 层初始化外设
 * @note 当前扩展NVM 为MCU内部Flash, 无外部引脚, 引脚循环为空;
 *       如切换为外部 SPI Flash, 需同步更新 s_ext_nvm_pins 引脚数组
 */
static sv_nvm_err_t sv_bsp_nvm_ext_nvm_init(void)
{
    #if 0
    const sv_bsp_nvm_pin_map_t *pin_map;
    sv_uint8_t                   i;

    /* 1. 获取扩展NVM 引脚映射表 */
    pin_map = sv_bsp_ext_nvm_cfg_get_pin_map();
    if (pin_map == SV_NULL) {
        return SV_NVM_ERROR;
    }

    /* 2. 配置GPIO引脚 (遍历引脚数组, 当前 MCU内部Flash 无外部引脚) */
    for (i = 0U; i < pin_map->pin_count; i++) {
        sv_hal_gpio_config_t gpio_cfg;

        gpio_cfg.gpio_pin              = pin_map->pins[i].pin;
        gpio_cfg.gpio_mode             = SV_GPIO_MODE_ALTERNATE;
        gpio_cfg.gpio_alternate_func   = pin_map->pins[i].alt_func;
        gpio_cfg.gpio_pull             = pin_map->pins[i].pull;
        gpio_cfg.gpio_level            = SV_GPIO_LEVEL_LOW;
        gpio_cfg.gpio_out_type         = SV_GPIO_OUT_TYPE_PP;

        if (hal_gpio_init(&gpio_cfg) != SV_OK) {
            /* 失败 → 逆序清理已初始化的引脚 */
            while (i > 0U) {
                i--;
                (void)hal_gpio_deinit_pin(pin_map->pins[i].pin);
            }
            return SV_NVM_ERROR;
        }
    }
#endif
    /* 3. 初始化 扩展NVM 时钟 */
    /* @note MCU内部Flash 无需额外时钟配置;
     *       如使用外部SPI Flash, 需在此配置对应 SPI 外设时钟 */

    /* 4. 初始化 扩展NVM 外设 (HAL层) */
    return sv_hal_ext_nvm_init();
}

/**
 * @brief 反初始化 MCU 扩展NVM (外设 → 时钟 → 引脚, 逆序)
 * @return SV_NVM_OK:成功
 * @note 此函数仅供本文件内部使用
 * @note 逆序: ① HAL 反初始化 → ② 引脚反初始化
 */
static sv_nvm_err_t sv_bsp_nvm_ext_nvm_deinit(void)
{
    const sv_bsp_nvm_pin_map_t *pin_map;
    sv_uint8_t                   i;

    /* 1. 反初始化 HAL 层 扩展NVM */
    (void)sv_hal_ext_nvm_deinit();

    /* 2. 反初始化GPIO引脚 (逆序) */
    pin_map = sv_bsp_ext_nvm_cfg_get_pin_map();
    if (pin_map != SV_NULL) {
        for (i = pin_map->pin_count; i > 0U; i--) {
            (void)hal_gpio_deinit_pin(pin_map->pins[i - 1U].pin);
        }
    }

    return SV_NVM_OK;
}

/**
 * @brief 根据统一物理地址查找对应设备, 返回设备类型及实际偏移地址
 * @param model NVM 芯片型号枚举 (输入), 匹配 NVM 设备类型
 * @param phys_addr 统一物理地址 (输入)
 * @param len 操作长度 (输入)
 * @return 路由结果 (is_found: 是否命中; type: 命中设备类型; actual_addr: 设备内偏移地址)
 * @note 此函数仅供本文件内部使用
 * @note 路由规则 (地址布局: NVM(EEPROM) 在低地址从0起, 扩展NVM 在高地址):
 *       1. phys_addr 和 (phys_addr+len) 均在 NVM 空间内
 *          → is_found=SV_TRUE, type=SV_NVM_TYPE_ONBOARD, actual_addr=phys_addr - nvm_base
 *       2. phys_addr 超出 NVM 空间, 但在 扩展NVM 范围内
 *          → is_found=SV_TRUE, type=SV_NVM_TYPE_EXT, actual_addr=phys_addr - ext_nvm_base
 *       3. 地址溢出 / 越界 / 设备未使能
 *          → is_found=SV_FALSE, actual_addr=0U (type 无效)
 */
static sv_bsp_nvm_route_result_t sv_bsp_nvm_find_device(sv_uint32_t phys_addr, sv_uint32_t len)
{
    sv_bsp_nvm_route_result_t result;
    sv_uint32_t nvm_base  = 0U;
    sv_uint32_t nvm_end   = 0U;
    sv_bool_t   nvm_found = SV_FALSE;
    sv_uint32_t ext_nvm_base   = 0U;
    sv_uint32_t ext_nvm_end    = 0U;
    sv_bool_t   ext_nvm_found  = SV_FALSE;
    sv_uint32_t end_addr;

    /* 默认未命中: is_found==SV_FALSE 时 type/actual_addr 无效 (已清零) */
    (void)memset(&result, 0, sizeof(result));

    /* 参数检查: 长度不能为 0 */
    if (len == 0U) {
        return result;
    }

    /* 计算结束地址, 防止 32 位整数溢出 */
    end_addr = phys_addr + len;
    if (end_addr < phys_addr) {
        return result;
    }

    /* 1. 收集 NVM 和 扩展NVM 设备信息 (固定槽位) */

    /* 1.1 NVM 槽位 (index=0, in_use 且 model 有效) */
    if (s_nvm_config_info[SV_NVM_TYPE_ONBOARD].in_use == SV_TRUE &&
        s_nvm_config_info[SV_NVM_TYPE_ONBOARD].model < SV_NVM_MODEL_NONE) {
        nvm_found = SV_TRUE;
        nvm_base  = s_nvm_config_info[SV_NVM_TYPE_ONBOARD].phys_base;
        nvm_end   = nvm_base + s_nvm_config_info[SV_NVM_TYPE_ONBOARD].total_size;
    }

    /* 1.2 扩展NVM 槽位 (index=1) */
    if (s_nvm_config_info[SV_NVM_TYPE_EXT].in_use == SV_TRUE) {
        ext_nvm_found = SV_TRUE;
        ext_nvm_base  = s_nvm_config_info[SV_NVM_TYPE_EXT].phys_base;
        ext_nvm_end   = ext_nvm_base + s_nvm_config_info[SV_NVM_TYPE_EXT].total_size;
    }

    /* 2. 判断 phys_addr 是否在 NVM 空间内 */
    if (nvm_found == SV_TRUE &&
        phys_addr >= nvm_base &&
        end_addr <= nvm_end) {
        /* 在 NVM 空间内 */
        result.type        = SV_NVM_TYPE_ONBOARD;
        result.is_found    = SV_TRUE;
        result.actual_addr = phys_addr - nvm_base;
        return result;
    }

    /* 3. 不在 NVM 空间, 扩展NVM 使能 → 返回 扩展NVM 路由 */
    if (ext_nvm_found == SV_TRUE &&
        phys_addr >= ext_nvm_base &&
        end_addr <= ext_nvm_end) {
        result.type        = SV_NVM_TYPE_EXT;
        result.is_found    = SV_TRUE;
        result.actual_addr = phys_addr - ext_nvm_base;   /* 转为设备内偏移 */
        return result;
    }

    /* 4. 地址无效 → 未命中 (is_found 保持 SV_FALSE) */
    result.is_found    = SV_FALSE;
    result.actual_addr = 0U;
    return result;
}

/**
 * @brief 读取NVM数据 (统一物理地址, 自动路由)
 * @param addr 统一物理地址 (输入)
 * @param data 数据缓冲区 (输出)
 * @param len  读取长度 (输入)
 * @return SV_NVM_OK:成功, 其他:失败
 * @note 内部调用 sv_bsp_nvm_find_device 自动路由到 扩展NVM 或 NVM
 */
sv_nvm_err_t sv_bsp_nvm_read(sv_uint32_t addr, sv_uint8_t *data, sv_uint32_t len)
{
    sv_bsp_nvm_route_result_t route;
    sv_nvm_err_t              rtnCode = SV_NVM_OK;

    /* 1. 检查初始化状态 */
    if (s_bsp_nvm_initialized == SV_FALSE) {
        return SV_NVM_ERROR_NOT_INIT;
    }

    /* 2. 参数检查 */
    if (data == SV_NULL) {
        return SV_NVM_ERROR_PARAM;
    }

    if (len == 0U) {
        return SV_NVM_ERROR_PARAM;
    }

    /* 3. 地址路由 */
    route = sv_bsp_nvm_find_device(addr, len);
    if (route.is_found == SV_FALSE) {
        return SV_NVM_ERROR_ADDR_OUT_RANGE;
    }

    /* 4. 按设备类型分发读取 */
    switch (route.type) {
    case SV_NVM_TYPE_EXT:
        /* 扩展NVM: actual_addr 是分区内偏移, 需加 MCU 绝对基地址 */
        rtnCode = sv_hal_ext_nvm_read(
            SV_NVM_EXT_NVM_START_ADDR_CFG + route.actual_addr, data, len);
        break;

    case SV_NVM_TYPE_ONBOARD:
    {
        sv_nvm_model_t nvm_model = s_nvm_config_info[SV_NVM_TYPE_ONBOARD].model;

        switch (nvm_model) {
        case SV_NVM_MODEL_AT24C08:
            /* 库返回 >0=实际字节数, <0=失败; reg_addr 为片内偏移(地址长度1字节) */
            if (sv_lib_at24c08_read((sv_uint16_t)route.actual_addr, 1U,
                                    data, len) <= 0) {
                rtnCode = SV_NVM_ERROR_READ_FAILED;
            }
            break;

        case SV_NVM_MODEL_AT24C16:
            /* 库返回 >0=实际字节数, <0=失败; reg_addr 为片内偏移(地址长度1字节) */
            if (sv_lib_at24c16_read((sv_uint16_t)route.actual_addr, 1U,
                                    data, len) <= 0) {
                rtnCode = SV_NVM_ERROR_READ_FAILED;
            }
            break;

        default:
            rtnCode = SV_NVM_ERROR_NOT_SUPPORTED;
            break;
        }

        /* AT24C08 分支已按"字节数>0 为成功"就地判定; AT24C16 分支为 SV_OK/SV_ERROR,
           此处统一收敛为 BSP NVM 错误码 */
        if (rtnCode != SV_OK) {
            rtnCode = SV_NVM_ERROR_READ_FAILED;
        }
        break;
    }

    default:
        rtnCode = SV_NVM_ERROR;
        break;
    }

    return rtnCode;
}

/**
 * @brief 写入NVM数据 (统一物理地址, 自动路由)
 * @param addr 统一物理地址 (输入)
 * @param data 数据缓冲区 (输入)
 * @param len  写入长度 (输入)
 * @return SV_NVM_OK:成功, 其他:失败
 * @note 内部调用 sv_bsp_nvm_find_device 自动路由到 扩展NVM 或 NVM
 */
sv_nvm_err_t sv_bsp_nvm_write(sv_uint32_t addr, const sv_uint8_t *data, sv_uint32_t len)
{
    sv_bsp_nvm_route_result_t route;
    sv_nvm_err_t              rtnCode = SV_NVM_OK;

    /* 1. 检查初始化状态 */
    if (s_bsp_nvm_initialized == SV_FALSE) {
        return SV_NVM_ERROR_NOT_INIT;
    }

    /* 2. 参数检查 */
    if (data == SV_NULL) {
        return SV_NVM_ERROR_PARAM;
    }

    if (len == 0U) {
        return SV_NVM_ERROR_PARAM;
    }

    /* 3. 地址路由 */
    route = sv_bsp_nvm_find_device(addr, len);
    if (route.is_found == SV_FALSE) {
        return SV_NVM_ERROR_ADDR_OUT_RANGE;
    }

    /* 4. 按设备类型分发写入 */
    switch (route.type) {
    case SV_NVM_TYPE_EXT:
        /* 扩展NVM: actual_addr 是分区内偏移, 需加 MCU 绝对基地址 */
        rtnCode = sv_hal_ext_nvm_write(
            SV_NVM_EXT_NVM_START_ADDR_CFG + route.actual_addr, data, len);
        break;

    case SV_NVM_TYPE_ONBOARD:
    {
        sv_nvm_model_t nvm_model = s_nvm_config_info[SV_NVM_TYPE_ONBOARD].model;

        switch (nvm_model) {
        case SV_NVM_MODEL_AT24C08:
            /* 库返回 >0=实际字节数, <0=失败; reg_addr 为片内偏移(地址长度1字节) */
            if (sv_lib_at24c08_write((sv_uint16_t)route.actual_addr, 1U,
                                     data, len) <= 0) {
                rtnCode = SV_NVM_ERROR_WRITE_FAILED;
            }
            break;

        case SV_NVM_MODEL_AT24C16:
            /* 库返回 >0=实际字节数, <0=失败; reg_addr 为片内偏移(地址长度1字节) */
            if (sv_lib_at24c16_write((sv_uint16_t)route.actual_addr, 1U,
                                     data, len) <= 0) {
                rtnCode = SV_NVM_ERROR_WRITE_FAILED;
            }
            break;

        default:
            rtnCode = SV_NVM_ERROR_NOT_SUPPORTED;
            break;
        }

        /* AT24C08 分支已按"字节数>0 为成功"就地判定; AT24C16 分支为 SV_OK/SV_ERROR,
           此处统一收敛为 BSP NVM 错误码 */
        if (rtnCode != SV_OK) {
            rtnCode = SV_NVM_ERROR_WRITE_FAILED;
        }
        break;
    }

    default:
        rtnCode = SV_NVM_ERROR;
        break;
    }

    return rtnCode;
}

/**
 * @brief 擦除NVM区域 (仅 扩展NVM 有效, 自动路由)
 */
sv_nvm_err_t sv_bsp_nvm_erase(sv_uint32_t addr, sv_uint32_t len)
{
    /* TODO: 实现擦除与自动路由 */
    (void)addr; (void)len;
    return SV_NVM_ERROR_NOT_SUPPORTED;
}




/**
 * @brief 获取板级 NVM 默认配置表
 * @note 板载 NVM 为单一设备(不支持多片并行), 型号由 nvm.model 决定
 *       (model==NONE 表示板级无 NVM 芯片)
 */
const sv_bsp_nvm_default_cfg_t *sv_bsp_nvm_get_default_cfg(void)
{
    return &s_bsp_nvm_default_cfg;
}
