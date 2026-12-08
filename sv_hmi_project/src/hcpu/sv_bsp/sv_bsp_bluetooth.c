/**
 * @file sv_bsp_bluetooth.c
 * @brief BSP层蓝牙模块实现 (调用HAL接口)
 */

#include "sv_bsp_bluetooth.h"
#include "sv_bsp_bluetooth_cfg.h"
#include "hal_bluetooth.h"
#include "hal_uart.h"
#include "common_uart.h"
#include "sv_bt936e_lib.h"
#include "hal_gpio.h"
#include <string.h>
#include "common_log.h"

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */
/** @brief 蓝牙命令发送缓冲大小(字节): [cmd_type(1字节)] + [params.data] 的拼帧上限 */
#define SV_BSP_BT_TX_BUF_SIZE       256U

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief BSP层蓝牙配置信息结构体(单实例: 当前生效配置 + 运行状态 + init 过程暂存)
 * @note  蓝牙为单实例设备; init 时保存生效配置, send_cmd/deinit 直接读缓存
 * @note  hal_cfg/ret/gpio_ret/pin_map/pin_item/pin_idx/gpio_cfg 仅在 init 过程中使用,
 *        由 deinit 随缓存一并清空; 初始化失败时 is_used 保持 SV_FALSE, 不会被 send_cmd 使用
 */
typedef struct {
    sv_bsp_bluetooth_default_cfg_t cfg;         /* 当前生效配置              */
    sv_bool_t                      is_used;     /* 初始化标记                */
    sv_hal_bluetooth_config_t      hal_cfg;     /* 步骤1: 下发给HAL的配置    */
    sv_bluetooth_err_t             ret;         /* init 过程返回码暂存       */
    sv_io_in_err_t                 gpio_ret;    /* init 过程GPIO返回码暂存   */
    const sv_bsp_bt_pin_map_t     *pin_map;     /* 步骤3: 引脚映射表指针     */
    const sv_bsp_bt_pin_item_t    *pin_item;    /* 步骤3: 当前引脚表项       */
    sv_uint8_t                     pin_idx;     /* 步骤3: 引脚遍历索引       */
    sv_hal_gpio_config_t           gpio_cfg;    /* 步骤3: 逐引脚GPIO配置     */
} sv_bsp_bluetooth_config_info_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/**
 * @brief 板级链路参数 (内部常量, 不参与Server层配置往返)
 * @note 链路参数类型由 common 层 sv_bt_link_cfg_t 定义, 此处仅按板级宏赋值
 */
static const sv_bt_link_cfg_t s_bsp_bt_link_cfg = {
    .uart = {
        .physical_channel = SV_BT_UART_PHYSICAL_CHANNEL_CFG,   /* UART 物理通道: UART1 */
        .baudrate         = SV_BT_UART_BAUDRATE_CFG,           /* UART 波特率: 115200 */
        .data_bits        = (sv_uart_data_bits_t)SV_BT_UART_DATA_BITS_CFG,    /* 数据位: 8 位 */
        .stop_bits        = (sv_uart_stop_bits_t)SV_BT_UART_STOP_BITS_CFG,    /* 停止位: 1 位 */
        .parity           = (sv_uart_parity_t)SV_BT_UART_PARITY_CFG,          /* 校验位: 无校验 */
        .flow_control     = (sv_uart_flow_control_t)SV_BT_UART_FLOW_CONTROL_CFG, /* 流控: 无流控 */
    },
    .i2c = {
        .physical_channel = (sv_uint8_t)SV_BT_I2C_PHYSICAL_CHANNEL_CFG,  /* I2C 物理通道: I2C0 */
        .slave_addr       = (sv_uint16_t)SV_BT_I2C_SLAVE_ADDR_CFG,       /* I2C 从机地址: 0x50 */
        .speed_mode       = (sv_i2c_speed_mode_t)SV_BT_I2C_SPEED_MODE_CFG,   /* I2C 速率: 快速模式 */
        .addressing       = (sv_i2c_addressing_t)SV_BT_I2C_ADDRESSING_CFG,   /* I2C 寻址: 7 位地址 */
    },
};

/** @brief 板级默认配置 (只读) */
static const sv_bsp_bluetooth_default_cfg_t s_bsp_bt_default_cfg = {
    .parm.bt_mode = (sv_bt_mode_t)SV_BT_CFG_MODE_CFG,               /* 工作模式: 板载芯片 */
    .parm.mode_cfg.module = (sv_bt_module_type_t)SV_BT_CFG_MODULE_TYPE_CFG, /* 模组型号: BT936E */
    .parm.mode_cfg.chip   = {
        .reserved = 0U,                                            /* 芯片模式保留位 */
    },
};

/** @brief 蓝牙配置信息实例 */
static sv_bsp_bluetooth_config_info_t s_bt_config_info;

/**
 * @brief 蓝牙命令发送缓冲 (文件内静态数组, 避免在调用方栈上占用 256 字节)
 * @note 由 sv_bsp_bluetooth_send_cmd() 拼帧使用, 函数返回前即使用完毕, 无需清空
 * @warning 非重入: 需保证所有调用点在同一线程内串行调用 (当前调用点均在 LVGL 线程)
 */
static sv_uint8_t s_bt_tx_buf[SV_BSP_BT_TX_BUF_SIZE];

/**
 * @brief 获取BSP层蓝牙默认配置参数
 * @return 默认配置指针 (只读, 恒为 &s_bsp_bt_default_cfg, 不会返回NULL)
 * @note 数据来源于 sv_bsp_bluetooth_cfg.h 板级常量, 无需初始化即可调用
 * @note 返回指针指向文件内静态常量, 内容不可修改, 跨调用稳定有效
 * @warning 单线程环境使用安全; 多线程并发读取无副作用(内容只读), 但禁止写入
 * @note Server层通过本接口获取板级默认值作为配置基底 (见 sv_server_bluetooth.c)
 */
const sv_bsp_bluetooth_default_cfg_t *sv_bsp_bluetooth_get_default_cfg(void)
{
    return &s_bsp_bt_default_cfg;
}

/**
 * @brief BSP层蓝牙模块初始化 (转换配置为HAL参数并调用HAL初始化)
 * @param[in] cfg 初始化配置指针 (输入, 通常由 sv_bsp_bluetooth_get_default_cfg() 获取后按需覆盖)
 * @return SV_BT_OK:成功
 * @return SV_BT_ERROR_PARAM:参数无效(cfg为空/module_type不支持)
 * @return 其他:HAL初始化失败或第三方协议库初始化失败 (透传对应错误码)
 * @note 执行流程 (按模式分支):
 *       步骤1 组装HAL配置 —— 链路参数仅 MODULE 模式需要, CHIP 模式只填 mode
 *       步骤2 调用 hal_bluetooth_init() —— 两种模式均执行
 *       步骤3 模组模式专有资源 —— 控制引脚初始化 + 串口初始化 + 第三方协议库
 *              初始化 (仅 MODULE; 串口初始化 = hal_uart_channel_init + hal_uart_start)
 *       步骤4 保存配置信息缓存 —— 供 sv_bsp_bluetooth_send_cmd() 分发时使用
 * @note CHIP 模式不依赖外部链路, 因此不初始化引脚与第三方库
 * @note 链路参数(波特率/数据位/停止位/校验/流控)取自文件内板级常量 s_bsp_bt_link_cfg,
 *       不从入参 cfg 读取, 上层(Server)无需感知链路细节
 * @note 步骤3 任一环节失败均会调用 hal_bluetooth_deinit() 回滚, 避免资源泄漏
 * @warning 重复调用会覆盖配置信息缓存, 上层需自行保证不重复初始化
 */
sv_bluetooth_err_t sv_bsp_bluetooth_init(const sv_bsp_bluetooth_default_cfg_t *cfg)
{
    sv_bsp_bluetooth_config_info_t *info = &s_bt_config_info;

    if (cfg == SV_NULL) {
        return SV_BT_ERROR_PARAM;
    }

    /* 过程量复位 (init 过程暂存于配置信息缓存, 由 deinit 统一清空) */
    info->ret      = SV_BT_OK;
    info->gpio_ret = SV_IO_IN_OK;
    info->pin_map  = SV_NULL;
    info->pin_item = SV_NULL;
    info->pin_idx  = 0U;

    /* GPIO配置模板 (逐引脚覆盖前的前置默认值) */
    info->gpio_cfg.gpio_pin            = 0U;
    info->gpio_cfg.gpio_mode           = SV_GPIO_MODE_INPUT;
    info->gpio_cfg.gpio_pull           = SV_GPIO_PULL_NONE;
    info->gpio_cfg.gpio_level          = SV_GPIO_LEVEL_LOW;
    info->gpio_cfg.gpio_out_type       = SV_GPIO_OUT_TYPE_PP;
    info->gpio_cfg.gpio_alternate_func = SV_GPIO_AF_GPIO;

    /* ╔═══════════════════════════════════════════════════════════╗ */
    /* ║ 步骤1: 组装HAL配置                                        ║ */
    /* ╚═══════════════════════════════════════════════════════════╝ */
    (void)memset(&info->hal_cfg, 0, sizeof(info->hal_cfg));
    info->hal_cfg.mode = cfg->parm.bt_mode;

    /* 仅模组模式需要外部链路参数 (芯片模式为板载蓝牙, 不依赖外部链路)
     * 链路(如UART)由模组型号决定, 链路参数取自BSP内部板级常量, 不取自入参 */
    if (cfg->parm.bt_mode == SV_BT_MODE_MODULE) {
        info->hal_cfg.module_cfg = s_bsp_bt_link_cfg;
    }

    /* ╔═══════════════════════════════════════════════════════════╗ */
    /* ║ 步骤2: 初始化HAL (两种模式均执行)                         ║ */
    /* ╚═══════════════════════════════════════════════════════════╝ */
    info->ret = hal_bluetooth_init(&info->hal_cfg);
    if (info->ret != SV_BT_OK) {
        return info->ret;
    }

    /* ╔═══════════════════════════════════════════════════════════╗ */
    /* ║ 步骤3: 模组模式专有资源 (控制引脚 + 第三方协议库)         ║ */
    /* ╚═══════════════════════════════════════════════════════════╝ */
    if (cfg->parm.bt_mode == SV_BT_MODE_MODULE) {
        /* 3.1 初始化模组控制引脚 (pin == 0 表示该引脚未使用, 跳过) */
        info->pin_map = sv_bsp_bluetooth_cfg_get_pin_map();
        for (info->pin_idx = 0U; info->pin_idx < info->pin_map->pin_count; info->pin_idx++) {
            info->pin_item = &info->pin_map->pins[info->pin_idx];
            if (info->pin_item->pin == 0U) {
                continue;
            }

            info->gpio_cfg.gpio_pin            = info->pin_item->pin;
            info->gpio_cfg.gpio_mode           = info->pin_item->gpio_mode;
            info->gpio_cfg.gpio_pull           = info->pin_item->pull;
            info->gpio_cfg.gpio_alternate_func = info->pin_item->alt_func;

            info->gpio_ret = hal_gpio_init(&info->gpio_cfg);
            if (info->gpio_ret != SV_IO_IN_OK) {
                (void)hal_bluetooth_deinit();
                return SV_BT_ERROR;
            }
        }

        /* 3.2 按模组类型初始化对应的第三方协议库 */
        switch (cfg->parm.mode_cfg.module) {
        case SV_BT_MODULE_BT936E: {
            /* 模组通信链路为 UART: 链路引脚已在步骤3.1配置, 此处完成串口初始化 */
            sv_hal_uart_channel_t uart_ch = (sv_hal_uart_channel_t)
                                            s_bsp_bt_link_cfg.uart.physical_channel;
            sv_hal_uart_config_t  uart_cfg;
            sv_bt936e_init_cfg_t  lib_cfg;

            /* 3.2.1 串口配置 (时钟/设备/波特率/数据位/停止位/校验/流控/FIFO/DMA) */
            (void)memset(&uart_cfg, 0, sizeof(uart_cfg));
            uart_cfg.physical_channel = uart_ch;
            uart_cfg.baudrate         = s_bsp_bt_link_cfg.uart.baudrate;
            uart_cfg.data_bits        = s_bsp_bt_link_cfg.uart.data_bits;
            uart_cfg.stop_bits        = s_bsp_bt_link_cfg.uart.stop_bits;
            uart_cfg.parity           = s_bsp_bt_link_cfg.uart.parity;
            uart_cfg.flow_control     = s_bsp_bt_link_cfg.uart.flow_control;
            uart_cfg.fifo_enable      = (sv_bool_t)SV_BT_UART_FIFO_EN_CFG;
            uart_cfg.dma_enable       = (sv_bool_t)SV_BT_UART_DMA_EN_CFG;
            uart_cfg.tx_fifo_level    = (uart_fifo_trg_lvl_t)SV_BT_UART_TX_FIFO_LEVEL_CFG;
            uart_cfg.rx_fifo_level    = (uart_fifo_trg_lvl_t)SV_BT_UART_RX_FIFO_LEVEL_CFG;

            /* 3.2.2 通道初始化 + 打开设备 (DMA 接收, 未打开则读写不可用) */
            if ((hal_uart_channel_init(&uart_cfg) != SV_UART_OK) ||
                (hal_uart_start(uart_ch) != SV_UART_OK)) {
                SV_LOG_INFO("[BSP_BT] uart ch=%d init failed\r\n", (int)uart_ch);
                (void)hal_bluetooth_deinit();
                return SV_BT_ERROR;
            }

            /* 3.2.3 模组协议库: 读写回调直接使用 HAL UART 读写接口 */
            lib_cfg.write_fn         = hal_uart_write;
            lib_cfg.read_fn          = hal_uart_read;
            lib_cfg.physical_channel = uart_ch;

            info->ret = sv_bt936e_lib_init(&lib_cfg);
            if (info->ret != SV_BT_OK) {
                (void)hal_uart_deinit(uart_ch);      /* 回滚已打开的串口 */
            }
            break;
        }

        case SV_BT_MODULE_BT9572:
            /* TODO: 待 sv_bt9572_lib 实现后接入 */
            info->ret = SV_BT_ERROR;
            break;

        default:
            info->ret = SV_BT_ERROR_PARAM;
            break;
        }
        if (info->ret != SV_BT_OK) {
            (void)hal_bluetooth_deinit();
            return info->ret;
        }
    }

    /* ╔═══════════════════════════════════════════════════════════╗ */
    /* ║ 步骤4: 保存配置信息缓存 (供 send_cmd 分发时使用)          ║ */
    /* ╚═══════════════════════════════════════════════════════════╝ */
    info->cfg     = *cfg;          /* 保存当前生效配置 */
    info->is_used = SV_TRUE;

    return SV_BT_OK;
}

/**
 * @brief BSP层蓝牙模块反初始化 (释放HAL资源)
 * @return SV_BT_OK:成功
 * @return 其他:HAL反初始化失败 (透传 hal_bluetooth_deinit() 返回值)
 * @note 执行顺序: 按 init 的逆序释放资源 (模组模式: 协议库 → 串口设备),
 *       再调用 hal_bluetooth_deinit() 释放HAL资源, 最后清除内部初始化标志
 * @note 无论HAL是否返回成功, 都会清空配置信息缓存,
 *       确保后续 sv_bsp_bluetooth_send_cmd() 返回 SV_BT_ERROR_NOT_INIT
 * @note 本接口不释放GPIO引脚资源 (对应模块暂无反初始化接口),
 *       如需完整清理请等待后续扩展
 * @note 与 sv_bsp_bluetooth_init() 配对调用
 */
sv_bluetooth_err_t sv_bsp_bluetooth_deinit(void)
{
    sv_bluetooth_err_t ret;

    /* 1. 逆序释放模组模式资源: 第三方协议库 → 串口设备 (BT936E 固定使用 UART) */
    if ((s_bt_config_info.is_used == SV_TRUE) &&
        (s_bt_config_info.cfg.parm.bt_mode == SV_BT_MODE_MODULE) &&
        (s_bt_config_info.cfg.parm.mode_cfg.module == SV_BT_MODULE_BT936E)) {
        (void)sv_bt936e_lib_deinit();
        (void)hal_uart_deinit((sv_hal_uart_channel_t)SV_BT_UART_PHYSICAL_CHANNEL_CFG);
    }

    /* 2. 释放HAL资源 */
    ret = hal_bluetooth_deinit();

    /* 3. 清空配置信息缓存 */
    (void)memset(&s_bt_config_info, 0, sizeof(s_bt_config_info));
    return ret;
}

/**
 * @brief BSP层发送蓝牙命令 (同步阻塞, 按 bt_mode 与 module_type 分发)
 * @param[in] cmd_cfg 命令配置指针 (输入: cmd_type + params.data/params.len)
 * @return SV_BT_OK:发送成功
 * @return SV_BT_ERROR_PARAM:参数无效(cmd_cfg为空/模式或模组类型不支持)
 * @return SV_BT_ERROR_NOT_INIT:模块未初始化 (未调用 sv_bsp_bluetooth_init)
 * @return SV_BT_ERROR_SEND_FAILED:底层写入失败 (写入字节数为负)
 * @note 内部拼帧格式: [cmd_type(1字节)] [params.data(可选)]
 *       —— 无参数时帧长为1字节; 有参数时帧长为 params.len + 1
 * @note 分发路径 (依据 init 时保存的配置信息缓存 s_bt_config_info):
 *       MODULE 模式 → 按 module_type 分发到对应第三方库 (如 sv_bt936e_lib_write)
 *       CHIP   模式 → 直接调用 hal_bluetooth_write()
 * @note 本函数为同步发送, 超时/重试由上层AT引擎管理, BSP层不做重试
 * @note 拼帧使用文件内静态缓冲 s_bt_tx_buf, 不占用调用方栈空间;
 *       该缓冲非重入, 需保证调用线程唯一 (当前调用点均在 LVGL 线程)
 * @warning params.len 超过 (SV_BSP_BT_TX_BUF_SIZE - 1) 会造成缓冲区溢出,
 *          调用方需保证入参长度合法 (当前映射表参数长度远小于此上限)
 */
sv_bluetooth_err_t sv_bsp_bluetooth_send_cmd(const sv_bluetooth_cmd_cfg_t *cmd_cfg)
{
    sv_uint32_t tx_len;
    sv_int32_t ret;

    if (cmd_cfg == SV_NULL) {
        return SV_BT_ERROR_PARAM;
    }

    if (!s_bt_config_info.is_used) {
        return SV_BT_ERROR_NOT_INIT;
    }

    /* 拼帧: [cmd_type(1B)] [params.data(可选)] */
    s_bt_tx_buf[0] = (sv_uint8_t)cmd_cfg->cmd_type;
    if (cmd_cfg->params.data != SV_NULL && cmd_cfg->params.len > 0U) {
        memcpy(&s_bt_tx_buf[1], cmd_cfg->params.data, cmd_cfg->params.len);
        tx_len = cmd_cfg->params.len + 1U;
    } else {
        tx_len = 1U;
    }
    /* 根据 bt_mode 分发 */
    switch (s_bt_config_info.cfg.parm.bt_mode) {
    case SV_BT_MODE_MODULE:
        /* 模组模式: 根据 module_type 分发给对应的 LIB */
        switch (s_bt_config_info.cfg.parm.mode_cfg.module) {
        case SV_BT_MODULE_BT936E:
            ret = sv_bt936e_lib_write(s_bt_tx_buf, tx_len);
            break;
        case SV_BT_MODULE_BT9572:
            /* TODO: 待 sv_bt9572_lib 实现后接入 */
            ret = SV_BT_ERROR;
            break;
        default:
            ret = SV_BT_ERROR_PARAM;
            break;
        }
        break;

    case SV_BT_MODE_CHIP:
        /* 芯片模式: 直接调用HAL层发送 */
        ret = hal_bluetooth_write(s_bt_tx_buf, tx_len);
        break;

    default:
        ret = SV_BT_ERROR_PARAM;
        break;
    }

    if (ret < 0) {
        return SV_BT_ERROR_SEND_FAILED;
    }
    return SV_BT_OK;
}

/**
 * @brief BSP层读取蓝牙原始数据 (非阻塞, 按 bt_mode 与 module_type 分发)
 * @param[out] data 接收缓冲区指针 (由调用方提供, 需保证至少 len 字节可写)
 * @param[in]  len  期望读取长度(字节)
 * @return 实际读取字节数, 0=暂无数据, 负数表示读取失败
 * @note 分发路径 (依据 init 时保存的配置信息缓存 s_bt_config_info):
 *       MODULE 模式 → 按 module_type 分发到对应第三方库 (如 sv_bt936e_lib_read)
 *       CHIP   模式 → 直接调用 hal_bluetooth_read()
 * @note 与 sv_bsp_bluetooth_send_cmd() 的分发规则一致 (同一链路收发对称)
 * @note 非阻塞: 无数据时立即返回0, 不会挂起等待
 * @note 应由Server层轮询任务周期性调用, 建议间隔 5~10ms
 * @note 返回值为负数时, 调用方不应将缓冲区内容视为有效数据
 * @note 本接口会检查模块是否已初始化, 未初始化返回 SV_BT_ERROR_NOT_INIT
 * @note 参数非法返回 SV_BT_ERROR_PARAM, 模式/模组不支持返回 SV_BT_ERROR
 */
sv_int32_t sv_bsp_bluetooth_read(sv_uint8_t *data, sv_uint32_t len)
{
    if (s_bt_config_info.is_used != SV_TRUE) {
        return (sv_int32_t)SV_BT_ERROR_NOT_INIT;
    }

    if ((data == SV_NULL) || (len == 0U)) {
        return (sv_int32_t)SV_BT_ERROR_PARAM;
    }

    /* 根据 bt_mode 分发 (与 send_cmd 对称) */
    switch (s_bt_config_info.cfg.parm.bt_mode) {
    case SV_BT_MODE_MODULE:
        /* 模组模式: 根据 module_type 分发给对应的 LIB */
        switch (s_bt_config_info.cfg.parm.mode_cfg.module) {
        case SV_BT_MODULE_BT936E:
            return sv_bt936e_lib_read(data, len);

        case SV_BT_MODULE_BT9572:
            /* TODO: 待 sv_bt9572_lib 实现后接入 */
            return (sv_int32_t)SV_BT_ERROR;

        default:
            return (sv_int32_t)SV_BT_ERROR_PARAM;
        }

    case SV_BT_MODE_CHIP:
        /* 芯片模式: 直接调用HAL层读取 (事件由 HAL 回调上送) */
        return hal_bluetooth_read(data, len);

    default:
        return (sv_int32_t)SV_BT_ERROR_PARAM;
    }
}

/**
 * @brief BSP层设置蓝牙事件回调 (直接透传到HAL层)
 * @param[in] callback 事件回调函数指针 (形参类型为 sv_bluetooth_event_data_t*)
 * @note 由上层(Server)注册; BSP不持有回调, 仅透传给 hal_bluetooth_event_callback()
 * @note 传入 SV_NULL 可清除已注册的回调
 * @note 回调在HAL接收上下文中执行, 回调内不应做耗时操作或调用阻塞接口
 */
void sv_bsp_bluetooth_event_callback(sv_bluetooth_event_callback_t callback)
{
    SV_LOG_INFO("[BSP_BT] event callback=%p\r\n", (void *)callback);
    hal_bluetooth_event_callback(callback);
}

/* ======================================================================
 * BLE 上行数据通道 (预留: 契约先行, 数据收包路径待接入)
 *   本层不持有任何状态, 全部接口直接透传到 HAL 层
 * ====================================================================== */

/**
 * @brief BSP层设置BLE上行数据就绪回调 (透传HAL)
 * @param[in] callback 数据回调函数指针 (形参类型为 sv_bt_ble_data_t*)
 * @note 由上层(Server)注册; BSP不持有回调, 仅透传到 hal_bluetooth_ble_data_callback()
 * @note 传入 SV_NULL 可清除已注册的回调
 * @note 回调在BLE协议栈上下文中执行, 回调内不应做耗时操作或调用阻塞接口
 */
void sv_bsp_bluetooth_ble_data_callback(sv_bt_ble_data_callback_t callback)
{
    SV_LOG_INFO("[BSP_BT] ble data callback=%p\r\n", (void *)callback);
    hal_bluetooth_ble_data_callback(callback);
}

/**
 * @brief BSP层启动BLE上行数据通道 (透传HAL)
 * @return SV_BT_OK:成功, SV_BT_ERROR_NOT_SUPPORT:未支持(预留)
 */
sv_bluetooth_err_t sv_bsp_bluetooth_ble_start(void)
{
    return hal_bluetooth_ble_start();
}

/**
 * @brief BSP层停止BLE上行数据通道 (透传HAL)
 * @return SV_BT_OK:成功, 其他:失败(HAL返回值)
 */
sv_bluetooth_err_t sv_bsp_bluetooth_ble_stop(void)
{
    return hal_bluetooth_ble_stop();
}

/**
 * @brief BSP层BLE下行发送数据到手机 (透传HAL)
 * @param[in] data 待发送数据指针 (输入, 不可为SV_NULL)
 *                 首字节为 cate_id (业务通道), 其后为业务负载, 由调用方自行组装
 * @param[in] len  数据总长度(字节, 含首字节 cate_id, 范围 2 ~ SV_BT_BLE_DATA_MAX_LEN+1)
 * @return SV_BT_OK:成功, 其他:HAL返回值 (未连接为 SV_BT_ERROR_NOT_CONNECTED)
 */
sv_bluetooth_err_t sv_bsp_bluetooth_ble_send(const sv_uint8_t *data,
                                             sv_uint32_t len)
{
    return hal_bluetooth_ble_send(data, len);
}
