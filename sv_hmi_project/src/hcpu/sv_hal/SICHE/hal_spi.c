/**
 * @file hal_spi.c
 * @brief SPI硬件抽象层实现 (SF32LB58X, 基于 RT-Thread SPI 设备驱动)
 * @date 2026-08-31
 * @note 基于 RT-Thread "总线 + 设备" 模型实现:
 *       bus —— 控制器总线, 由 BSP 注册 (名称 "spiN"), 同一总线上可挂多个从设备, 为共享资源
 *       dev —— 挂在总线上的从设备 (含CS/配置), HAL 首次使用时按 dev_name 自行挂载
 * @note 管脚复用 (HAL_PIN_Set) 属板级配置, 由 sv_board 的 bsp_pinmux.c 负责, 本层不处理
 * @note 实现参考:
 *       - 同目录 hal_i2c.c (设备查找/打开/配置/资源表的完整写法)
 *       - SDK 示例: example/rt_device/spi/flash/src/main.c
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_log.h"
#include "hal_spi.h"
#include "common_typedefs.h"
#include "common_spi.h"
#include "bf0_hal.h"
#include "bf0_hal_rcc.h"
#include "drv_spi.h"        /* rt_hw_spi_device_attach() */

#include <stddef.h>
#include <string.h>
#include <rtthread.h>
#include <rtdevice.h>

/* ======================================================================
 * 思澈 SF32LB5X 平台实现 - 基于 RT-Thread SPI 设备驱动
 * ====================================================================== */

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */
/* 设备名直接在下方资源表中给出 ("svspi1" ~ "svspi4"), 无需额外宏 */

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief SPI通道资源结构体 (含硬件资源和运行状态)
 * @note RT-Thread SPI 采用"总线 + 设备"模型:
 *       bus   —— 控制器总线, 由 BSP 注册, 名称为 "spiN"
 *       dev   —— 挂在总线上的从设备(含CS/配置), HAL 需自行挂载并配置
 */
typedef struct {
    sv_hal_spi_channel_t       physical_channel;   /* 物理通道号              */
    const char                *bus_name;           /* RT-Thread SPI总线设备名 */
    const char                *dev_name;           /* HAL挂载的SPI从设备名    */
    RCC_MODULE_TYPE            clock_id;           /* SPI时钟模块 (RCC_MOD_SPIx) */
    rt_device_t                bus;                /* 缓存的SPI总线句柄       */
    struct rt_spi_device      *dev;                /* 缓存的SPI从设备句柄     */
    sv_bool_t                  initialized;        /* 初始化标记              */
} sv_hal_spi_resource_t;

/**
 * @brief 初始化过程上下文 (集中管理局部变量, 便于统一回滚)
 */
typedef struct {
    sv_hal_spi_resource_t     *res;    /* 资源表元素                  */
    rt_device_t                bus;    /* 已打开的总线句柄            */
    struct rt_spi_device      *dev;    /* 已打开/已挂载的从设备句柄   */
    struct rt_spi_configuration cfg;   /* RT-Thread SPI 配置           */
} sv_hal_spi_channel_init_ctx_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief SPI通道硬件资源映射表 (含运行状态), 数组下标=物理通道号
 *  @note 通道号与芯片SPI硬件编号一一对应: 通道N → SPI N → "spiN" → RCC_MOD_SPIN
 *  @note 通道0 在 SF32LB58X 上无对应硬件 (芯片仅 SPI1 ~ SPI4),
 *        故 clock_id 置为 RCC_MOD_INVALID, 初始化时跳过时钟使能
 *  @note 通道N 实际可用与否取决于板级 rtconfig.h 中的 BSP_USING_SPIN 配置,
 *        未启用的通道 rt_device_find() 会返回 RT_NULL
 *  @warning 不可用 0 作为"无效模块"标记: RCC_MOD_DMAC1 枚举值为 0, 会被误开启
 */
static sv_hal_spi_resource_t s_spi_resource[SV_HAL_SPI_CHANNEL_MAX] = {
    { .physical_channel = 0, .bus_name = "spi0", .dev_name = "svspi0",
      .clock_id = RCC_MOD_INVALID },
    { .physical_channel = 1, .bus_name = "spi1", .dev_name = "svspi1",
      .clock_id = RCC_MOD_SPI1 },
    { .physical_channel = 2, .bus_name = "spi2", .dev_name = "svspi2",
      .clock_id = RCC_MOD_SPI2 },
#if defined(SV_BSP_SOC_SF32LB58X)
    { .physical_channel = 3, .bus_name = "spi3", .dev_name = "svspi3",
      .clock_id = RCC_MOD_SPI3 },
    { .physical_channel = 4, .bus_name = "spi4", .dev_name = "svspi4",
      .clock_id = RCC_MOD_SPI4 },
#else
    { .physical_channel = 3, .bus_name = "spi3", .dev_name = "svspi3",
      .clock_id = RCC_MOD_INVALID }, /* 57x 无 SPI3 */
    { .physical_channel = 4, .bus_name = "spi4", .dev_name = "svspi4",
      .clock_id = RCC_MOD_INVALID }, /* 57x 无 SPI4 */
#endif
};

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

/**
 * @brief 校验通道合法性并返回资源表元素
 * @param[in] physical_channel SPI物理通道
 * @return 资源表元素指针, 非法通道返回 SV_NULL
 */
static sv_hal_spi_resource_t *sv_hal_spi_get_resource(sv_hal_spi_channel_t physical_channel);

/**
 * @brief 工作模式 + 位序 + 主从 → RT-Thread SPI mode 位掩码
 * @param[in] config SPI配置
 * @return RT-Thread rt_spi_configuration.mode 值
 * @warning 调用前必须先通过 sv_hal_spi_check_config() 校验, 否则返回值存在歧义:
 *          MODE_0 + LSB + MASTER 的组合计算结果同为 0, 与非法入参的返回 0 无法区分
 */
static sv_uint16_t sv_hal_spi_mode_to_flag(const sv_hal_spi_config_t *config);

/**
 * @brief 校验SPI配置合法性 (角色/模式/位序/数据宽度)
 * @param[in] config SPI配置
 * @return SV_SPI_OK:合法, 其他:错误码
 */
static sv_spi_err_t sv_hal_spi_check_config(const sv_hal_spi_config_t *config);

/**
 * @brief 按HAL配置填充RT-Thread配置结构体 (含默认值与范围处理)
 * @param[in]  config HAL配置
 * @param[out] cfg    待填充的RT-Thread配置
 */
static void sv_hal_spi_build_config(const sv_hal_spi_config_t *config,
                                    struct rt_spi_configuration *cfg);

/**
 * @brief 初始化失败时回滚已获取的RT-Thread资源
 * @param[in] ctx 初始化上下文 (仅使用 bus / dev 字段)
 * @note SPI总线的 rt_device 无 open/close 回调, 关闭仅递减引用计数, 不影响硬件
 */
static void sv_hal_spi_rollback(const sv_hal_spi_channel_init_ctx_t *ctx);

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

/**
 * @brief 初始化SPI模块
 * @retval SV_SPI_OK 成功
 * @details 复位模块内部软件状态(各通道总线/从设备句柄与初始化标记),
 *          应在通道初始化前调用一次;
 *          SPI 时钟与总线/设备配置由 hal_spi_channel_init 按通道完成
 */
sv_spi_err_t hal_spi_init(void)
{
    sv_uint8_t i;

    /* 复位资源表软状态 (总线/从设备句柄按需在通道初始化时打开) */
    for (i = 0U; i < (sv_uint8_t)SV_HAL_SPI_CHANNEL_MAX; i++) {
        s_spi_resource[i].bus         = RT_NULL;
        s_spi_resource[i].dev         = RT_NULL;
        s_spi_resource[i].initialized = SV_FALSE;
    }

    SV_LOG_INFO("[HAL SPI] module init OK, channel_max=%d", (int)SV_HAL_SPI_CHANNEL_MAX);
    return SV_SPI_OK;
}

/**
 * @brief 配置并使能单个SPI通道（思澈平台）
 * @param[in] cfg SPI通道配置参数 (通道在cfg中指定)
 * @return SV_SPI_OK:成功, 其他:失败
 * @note 流程: 校验配置 → 使能时钟 → 查找总线 → 查找/挂载从设备 → 打开设备 → 配置模式/速率/位宽
 * @note 幂等: 已初始化的通道重复调用直接返回 SV_SPI_OK, 配置变更需先 deinit
 * @note 未配置的 max_hz / data_width (填0) 会取 common_spi.h 中的默认值
 */
sv_spi_err_t hal_spi_channel_init(const sv_hal_spi_config_t *cfg)
{
    sv_hal_spi_channel_init_ctx_t ctx;
    sv_spi_err_t          err;

    /* ① 参数校验 */
    if (cfg == SV_NULL) {
        SV_LOG_INFO("[HAL SPI] hal_spi_channel_init: cfg is NULL");
        return SV_SPI_ERROR_PARAM;
    }

    ctx.res = sv_hal_spi_get_resource(cfg->physical_channel);
    if (ctx.res == SV_NULL) {
        SV_LOG_INFO("[HAL SPI] hal_spi_channel_init: channel %d invalid",
                    cfg->physical_channel);
        return SV_SPI_ERROR_PARAM;
    }

    /* ② 已初始化则直接返回成功 (幂等) */
    if (ctx.res->initialized == SV_TRUE) {
        return SV_SPI_OK;
    }

    /* ③ 配置合法性校验 (角色/模式/位序/数据宽度) */
    err = sv_hal_spi_check_config(cfg);
    if (err != SV_SPI_OK) {
        SV_LOG_INFO("[HAL SPI] hal_spi_channel_init: ch%d config invalid, err=%d",
                    ctx.res->physical_channel, err);
        return err;
    }

    (void)memset(&ctx.cfg, 0, sizeof(ctx.cfg));
    ctx.bus = RT_NULL;
    ctx.dev = RT_NULL;

    /* ④ 使能SPI模块时钟 (必须在访问/打开设备之前, 否则寄存器访问异常)
     *    clock_id 为 RCC_MOD_INVALID 表示该通道无对应硬件 (如通道0), 直接判定无设备
     */
    if (ctx.res->clock_id == RCC_MOD_INVALID) {
        SV_LOG_INFO("[HAL SPI] hal_spi_channel_init: ch%d no hardware module",
                    ctx.res->physical_channel);
        return SV_SPI_ERROR_NO_DEVICE;
    }

    if (!HAL_RCC_IsModuleEnabled(ctx.res->clock_id)) {
        HAL_RCC_EnableModule(ctx.res->clock_id);
    }

    /* ⑤ 查找 RT-Thread SPI 总线设备
     *    总线由 BSP 注册, 是否注册取决于板级 rtconfig.h 中的 BSP_USING_SPIN 配置
     */
    ctx.bus = rt_device_find(ctx.res->bus_name);
    if (ctx.bus == RT_NULL) {
        SV_LOG_INFO("[HAL SPI] hal_spi_channel_init: find bus %s failed (check BSP_USING_SPI%d)",
                    ctx.res->bus_name, ctx.res->physical_channel);
        return SV_SPI_ERROR_NO_DEVICE;
    }

    /* ⑥ 打开总线 (SPI总线的rt_device无open回调, 此调用仅做引用计数) */
    if (rt_device_open(ctx.bus, RT_DEVICE_FLAG_RDWR) != RT_EOK) {
        SV_LOG_INFO("[HAL SPI] hal_spi_channel_init: open bus %s failed", ctx.res->bus_name);
        ctx.bus = RT_NULL;
        return SV_SPI_ERROR;
    }

    /* ⑦ 查找从设备; 未挂载过则先挂载再查找 (幂等, 避免重复attach导致重复注册) */
    ctx.dev = (struct rt_spi_device *)rt_device_find(ctx.res->dev_name);
    if (ctx.dev == RT_NULL) {
        if (rt_hw_spi_device_attach(ctx.res->bus_name, ctx.res->dev_name) != RT_EOK) {
            SV_LOG_INFO("[HAL SPI] hal_spi_channel_init: attach %s to %s failed",
                        ctx.res->dev_name, ctx.res->bus_name);
            sv_hal_spi_rollback(&ctx);
            return SV_SPI_ERROR;
        }

        ctx.dev = (struct rt_spi_device *)rt_device_find(ctx.res->dev_name);
        if (ctx.dev == RT_NULL) {
            SV_LOG_INFO("[HAL SPI] hal_spi_channel_init: find %s after attach failed",
                        ctx.res->dev_name);
            sv_hal_spi_rollback(&ctx);
            return SV_SPI_ERROR;
        }
    }

    /* ⑧ 打开从设备 */
    if (rt_device_open((rt_device_t)ctx.dev, RT_DEVICE_FLAG_RDWR) != RT_EOK) {
        SV_LOG_INFO("[HAL SPI] hal_spi_channel_init: open dev %s failed", ctx.res->dev_name);
        ctx.dev = RT_NULL;
        sv_hal_spi_rollback(&ctx);
        return SV_SPI_ERROR;
    }

    /* ⑨ 配置模式/速率/位宽 */
    sv_hal_spi_build_config(cfg, &ctx.cfg);

    if (rt_spi_configure(ctx.dev, &ctx.cfg) != RT_EOK) {
        SV_LOG_INFO("[HAL SPI] hal_spi_channel_init: configure %s failed", ctx.res->dev_name);
        sv_hal_spi_rollback(&ctx);
        return SV_SPI_ERROR;
    }

    /* ⑩ 缓存句柄并标记初始化完成 */
    ctx.res->bus         = ctx.bus;
    ctx.res->dev         = ctx.dev;
    ctx.res->initialized = SV_TRUE;

    SV_LOG_INFO("[HAL SPI] hal_spi_channel_init: %s on %s OK (mode=%d hz=%d width=%d)",
                ctx.res->dev_name, ctx.res->bus_name,
                ctx.cfg.mode, ctx.cfg.max_hz, ctx.cfg.data_width);

    return SV_SPI_OK;
}

/**
 * @brief 反初始化SPI外设
 * @param[in] physical_channel SPI物理通道
 * @return SV_SPI_OK:成功, 其他:失败
 * @note 幂等: 未初始化的通道直接返回 SV_SPI_OK
 * @note RT-Thread 无 spi device detach 接口, 仅关闭设备不卸载, 重复 init 会复用首次挂载的设备
 */
sv_spi_err_t hal_spi_deinit(sv_hal_spi_channel_t physical_channel)
{
    sv_hal_spi_resource_t *res;

    res = sv_hal_spi_get_resource(physical_channel);
    if (res == SV_NULL) {
        SV_LOG_INFO("[HAL SPI] hal_spi_deinit: channel %d invalid",
                    physical_channel);
        return SV_SPI_ERROR_PARAM;
    }

    /* 未初始化则直接返回成功 (幂等) */
    if (res->initialized != SV_TRUE) {
        return SV_SPI_OK;
    }

    /* 关闭从设备与总线
     * @note RT-Thread 未提供 spi device detach 接口, rt_hw_spi_device_attach()
     *       内部 rt_malloc 的 rt_spi_device 无法释放, 故仅关闭不卸载;
     *       重复 deinit→init 时会复用首次挂载的设备, 不会产生额外内存开销
     */
    if (res->dev != RT_NULL) {
        (void)rt_device_close((rt_device_t)res->dev);
        res->dev = RT_NULL;
    }

    if (res->bus != RT_NULL) {
        (void)rt_device_close(res->bus);
        res->bus = RT_NULL;
    }

    res->initialized = SV_FALSE;

    SV_LOG_INFO("[HAL SPI] hal_spi_deinit: %s done", res->dev_name);

    return SV_SPI_OK;
}

/**
 * @brief SPI读取数据 (半双工, 只接收)
 * @param[in]  physical_channel SPI物理通道
 * @param[out] data             接收数据缓冲区指针
 * @param[in]  len              期望读取的数据长度
 * @return 实际读取的字节数, 负数表示失败
 * @note 调用前须先 hal_spi_channel_init(), 未初始化返回 SV_SPI_ERROR_NOT_INIT
 */
sv_int32_t hal_spi_read(sv_hal_spi_channel_t physical_channel,
                        sv_uint8_t *data,
                        sv_uint32_t len)
{
    sv_hal_spi_resource_t *res;
    rt_size_t              ret;

    res = sv_hal_spi_get_resource(physical_channel);
    if (res == SV_NULL) {
        return (sv_int32_t)SV_SPI_ERROR_PARAM;
    }

    if ((res->initialized != SV_TRUE) || (res->dev == RT_NULL)) {
        SV_LOG_INFO("[HAL SPI] hal_spi_read: ch%d not initialized",
                    physical_channel);
        return (sv_int32_t)SV_SPI_ERROR_NOT_INIT;
    }

    if ((data == SV_NULL) || (len == 0U)) {
        return (sv_int32_t)SV_SPI_ERROR_PARAM;
    }

    ret = rt_spi_recv(res->dev, (void *)data, (rt_size_t)len);
    if (ret != (rt_size_t)len) {
        SV_LOG_INFO("[HAL SPI] hal_spi_read: %s recv want=%d got=%d",
                    res->dev_name, len, ret);
        return (sv_int32_t)SV_SPI_ERROR;
    }

    return (sv_int32_t)ret;
}

/**
 * @brief SPI写入数据 (半双工, 只发送)
 * @param[in] physical_channel SPI物理通道
 * @param[in] data             待发送数据缓冲区指针
 * @param[in] len              数据长度
 * @return 实际写入的字节数, 负数表示失败
 * @note 调用前须先 hal_spi_channel_init(), 未初始化返回 SV_SPI_ERROR_NOT_INIT
 */
sv_int32_t hal_spi_write(sv_hal_spi_channel_t physical_channel,
                         const sv_uint8_t *data,
                         sv_uint32_t len)
{
    sv_hal_spi_resource_t *res;
    rt_size_t              ret;

    res = sv_hal_spi_get_resource(physical_channel);
    if (res == SV_NULL) {
        return (sv_int32_t)SV_SPI_ERROR_PARAM;
    }

    if ((res->initialized != SV_TRUE) || (res->dev == RT_NULL)) {
        SV_LOG_INFO("[HAL SPI] hal_spi_write: ch%d not initialized",
                    physical_channel);
        return (sv_int32_t)SV_SPI_ERROR_NOT_INIT;
    }

    if ((data == SV_NULL) || (len == 0U)) {
        return (sv_int32_t)SV_SPI_ERROR_PARAM;
    }

    ret = rt_spi_send(res->dev, (const void *)data, (rt_size_t)len);
    if (ret != (rt_size_t)len) {
        SV_LOG_INFO("[HAL SPI] hal_spi_write: %s send want=%d got=%d",
                    res->dev_name, len, ret);
        return (sv_int32_t)SV_SPI_ERROR;
    }

    return (sv_int32_t)ret;
}

/**
 * @brief SPI全双工传输 (同时收发, 字节数相同)
 * @param[in]  physical_channel SPI物理通道
 * @param[in]  tx_data          待发送数据缓冲区指针
 * @param[out] rx_data          接收数据缓冲区指针
 * @param[in]  len              传输长度(字节)
 * @return 实际传输的字节数, 负数表示失败
 * @note 调用前须先 hal_spi_channel_init(), 未初始化返回 SV_SPI_ERROR_NOT_INIT
 * @note data_width > 8 时, len 应为 (data_width/8) 的整数倍
 */
sv_int32_t hal_spi_transfer(sv_hal_spi_channel_t physical_channel,
                            const sv_uint8_t *tx_data,
                            sv_uint8_t *rx_data,
                            sv_uint32_t len)
{
    sv_hal_spi_resource_t *res;
    rt_size_t              ret;

    res = sv_hal_spi_get_resource(physical_channel);
    if (res == SV_NULL) {
        return (sv_int32_t)SV_SPI_ERROR_PARAM;
    }

    if ((res->initialized != SV_TRUE) || (res->dev == RT_NULL)) {
        SV_LOG_INFO("[HAL SPI] hal_spi_transfer: ch%d not initialized",
                    physical_channel);
        return (sv_int32_t)SV_SPI_ERROR_NOT_INIT;
    }

    if ((tx_data == SV_NULL) || (rx_data == SV_NULL) || (len == 0U)) {
        return (sv_int32_t)SV_SPI_ERROR_PARAM;
    }

    ret = rt_spi_transfer(res->dev, (const void *)tx_data, (void *)rx_data,
                          (rt_size_t)len);
    if (ret != (rt_size_t)len) {
        SV_LOG_INFO("[HAL SPI] hal_spi_transfer: %s xfer want=%d got=%d",
                    res->dev_name, len, ret);
        return (sv_int32_t)SV_SPI_ERROR;
    }

    return (sv_int32_t)ret;
}

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */

/**
 * @brief 校验通道合法性并返回资源表元素
 */
static sv_hal_spi_resource_t *sv_hal_spi_get_resource(sv_hal_spi_channel_t physical_channel)
{
    if (physical_channel >= SV_HAL_SPI_CHANNEL_MAX) {
        return SV_NULL;
    }

    return &s_spi_resource[physical_channel];
}

/**
 * @brief 工作模式 + 位序 + 主从 → RT-Thread SPI mode 位掩码
 */
static sv_uint16_t sv_hal_spi_mode_to_flag(const sv_hal_spi_config_t *config)
{
    sv_uint16_t flag = 0U;

    /* CPOL/CPHA 组合 → RT_SPI_MODE_x */
    switch (config->mode) {
    case SV_SPI_MODE_0:
        flag |= RT_SPI_MODE_0;
        break;
    case SV_SPI_MODE_1:
        flag |= RT_SPI_MODE_1;
        break;
    case SV_SPI_MODE_2:
        flag |= RT_SPI_MODE_2;
        break;
    case SV_SPI_MODE_3:
        flag |= RT_SPI_MODE_3;
        break;
    default:
        return 0U;
    }

    /* 位序 */
    if (config->bit_order == SV_SPI_MSB_FIRST) {
        flag |= RT_SPI_MSB;
    } else {
        flag |= RT_SPI_LSB;
    }

    /* 主从角色 */
    if (config->role == SV_SPI_ROLE_MASTER) {
        flag |= RT_SPI_MASTER;
    } else {
        flag |= RT_SPI_SLAVE;
    }

    return flag;
}

/**
 * @brief 校验SPI配置合法性 (角色/模式/位序/数据宽度)
 */
static sv_spi_err_t sv_hal_spi_check_config(const sv_hal_spi_config_t *config)
{
    /* 当前平台仅支持主机模式 */
    if (config->role != SV_SPI_ROLE_MASTER) {
        SV_LOG_INFO("[HAL SPI] slave mode not supported");
        return SV_SPI_ERROR_NOT_SUPPORT;
    }

    /* 工作模式 */
    if ((config->mode != SV_SPI_MODE_0) && (config->mode != SV_SPI_MODE_1) &&
        (config->mode != SV_SPI_MODE_2) && (config->mode != SV_SPI_MODE_3)) {
        SV_LOG_INFO("[HAL SPI] mode %d invalid", config->mode);
        return SV_SPI_ERROR_PARAM;
    }

    /* 位序 */
    if ((config->bit_order != SV_SPI_MSB_FIRST) &&
        (config->bit_order != SV_SPI_LSB_FIRST)) {
        SV_LOG_INFO("[HAL SPI] bit order %d invalid", config->bit_order);
        return SV_SPI_ERROR_PARAM;
    }

    /* 数据宽度: 0 表示未配置, 取默认值; 非 0 须在 [4, 32] 区间 */
    if (config->data_width != 0U) {
        if ((config->data_width < SV_SPI_DATA_WIDTH_MIN) ||
            (config->data_width > SV_SPI_DATA_WIDTH_MAX)) {
            SV_LOG_INFO("[HAL SPI] data width %d out of range [%d, %d]",
                        config->data_width,
                        SV_SPI_DATA_WIDTH_MIN, SV_SPI_DATA_WIDTH_MAX);
            return SV_SPI_ERROR_PARAM;
        }
    }

    return SV_SPI_OK;
}

/**
 * @brief 按HAL配置填充RT-Thread配置结构体 (含默认值与范围处理)
 */
static void sv_hal_spi_build_config(const sv_hal_spi_config_t *config,
                                    struct rt_spi_configuration *cfg)
{
    cfg->mode = (rt_uint8_t)sv_hal_spi_mode_to_flag(config);

    /* 速率: 0 表示未配置, 取默认值 */
    cfg->max_hz = (config->max_hz != 0U) ? config->max_hz
                                         : (rt_uint32_t)SV_SPI_DEFAULT_MAX_HZ;

    /* 数据宽度: 0 表示未配置, 取默认值 */
    cfg->data_width = (config->data_width != 0U)
                      ? (rt_uint8_t)config->data_width
                      : (rt_uint8_t)SV_SPI_DEFAULT_DATA_WIDTH;

    /* 帧格式: Motorola SPI (与SDK示例一致; TI/微线等格式当前HAL未开放配置) */
    cfg->frameMode = RT_SPI_MOTO;
}

/**
 * @brief 初始化失败时回滚已获取的RT-Thread资源
 */
static void sv_hal_spi_rollback(const sv_hal_spi_channel_init_ctx_t *ctx)
{
    if (ctx->dev != RT_NULL) {
        (void)rt_device_close((rt_device_t)ctx->dev);
    }

    if (ctx->bus != RT_NULL) {
        (void)rt_device_close(ctx->bus);
    }
}
