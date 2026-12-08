/**
 * @file sv_server_nvm.c
 * @brief NVM服务层实现 (单一设备 + 地址自动判定耐久写 + 磨损均衡算法)
 * @date 2026-06-08
 * @note 初始化一步完成: init(cfg) 自动完成 BSP硬件 + 参数注册表
 *       耐久写根据逻辑地址空间自动判定, 用户不需要声明 is_durable
 *       读/写操作同步阻塞, 直接调用硬件接口, 无惰性探查/脏标记
 */

#include "sv_server_nvm.h"
#include "sv_bsp_nvm_cfg.h"
#include "common_log.h"
#include "sv_os.h"
#include <string.h>

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief 服务层 NVM 参数注册表项
 */
typedef struct {
    sv_uint32_t          addr;                   /* 逻辑地址                   */
    sv_uint32_t          len;                    /* 数据长度                   */
    sv_bool_t            is_durable;             /* 是否在耐久区(由地址自动判定) */
    sv_uint8_t           dur_index;              /* 耐久参数序号(0,1,2...耐久参数专用) */
    sv_uint32_t          write_index;            /* 耐久写序号 (当前写入序号)   */
    const char          *name;                   /* 参数名 (调试用, 可为NULL)   */
    sv_bool_t            in_use;                 /* 此项是否有效                */
} s_nvm_param_t;

/**
 * @brief NVM线程内 命令-结果 共享单元 (tx_process 执行并上报)
 * @note 只在 NVM 线程内访问, 无需加锁
 */
typedef struct {
    sv_nvm_cmd_cfg_t         cmd;        /* 当前待执行命令          */
    sv_server_nvm_result_t   result;     /* 命令执行结果            */
} sv_server_nvm_shared_t;

/**
 * @brief NVM服务层全局变量集合 (统一收纳本文件所有文件级变量, 便于管理查看)
 */
typedef struct {
    sv_server_nvm_default_cfg_t s_default_cfg;                          /* 默认配置缓存               */
    sv_bool_t                   s_default_cfg_ready;                    /* 默认配置就绪标志           */
    sv_bool_t                   s_server_nvm_initialized;               /* 服务层是否已初始化         */
    sv_queue_t                  s_nvm_cfg_queue;                        /* 命令配置接收队列           */
    sv_queue_t                  s_nvm_result_queue;                     /* 最终结果发送队列           */
    sv_thread_t                 s_nvm_task_handle;                      /* NVM线程句柄                */
    sv_uint32_t                 s_board_total_size;                     /* NVM 总容量                 */
    sv_uint32_t                 s_durable_zone_size;                    /* 用户视角耐久区大小         */
    sv_uint32_t                 s_nondurable_offset;                    /* 普通区物理偏移             */
    s_nvm_param_t               s_param_list[SV_SERVER_NVM_PARAM_MAX];  /* 参数注册表(静态数组)       */
    sv_uint8_t                  s_param_count;                          /* 已用条目数                 */
    sv_uint8_t                  s_durable_count;                        /* 耐久参数个数               */
    sv_server_nvm_shared_t      s_nvm_shared;                           /* NVM线程内共享单元          */
} s_nvm_var_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief NVM服务层全局变量 */
static s_nvm_var_t s_nvm_var = {
    .s_default_cfg_ready      = SV_FALSE,
    .s_server_nvm_initialized = SV_FALSE,
    .s_nvm_cfg_queue          = {SV_NULL},
    .s_nvm_result_queue       = {SV_NULL},
    .s_nvm_task_handle        = {SV_NULL},
};

/**
 * @brief 默认仪表参数表
 * @note 耐久区 (逻辑 0~511, 连续字节偏移, 每个参数占用 72 字节物理空间)
 *       普通区 (逻辑地址 ≥ 512, 直接映射到物理空间)
 */
static const sv_server_nvm_param_item_t s_default_params[] = {
    /* ====== 耐久区 (逻辑 0~511, 连续字节偏移, 每个参数占用 72 字节物理空间) ====== */
    {
        .addr = 0x0000,
        .len  = 4U,
        .name = "Odometer"
    },                                                      /* 字节 0-3   */
    {
        .addr = 0x0004,
        .len  = 4U,
        .name = "TripAFlag"
    },                                                      /* 字节 4-7   */
    {
        .addr = 0x0008,
        .len  = 4U,
        .name = "TripATime"
    },                                                      /* 字节 8-11  */
    {
        .addr = 0x000C,
        .len  = 1U,
        .name = "AveFuelConsump"
    },                                                      /* 字节 12    */
    {
        .addr = 0x000D,
        .len  = 4U,
        .name = "TotalFuelConsump"
    },                                                      /* 字节 13-16 */
    {
        .addr = 0x0011,
        .len  = 4U,
        .name = "OdoThisIgnCycle"
    },                                                      /* 字节 17-20 */

    /* ====== 普通区 (逻辑地址 ≥ 512, 直接映射到物理空间) ====== */
    /* 显示设置 (极少变更) */
    {
        .addr = 0x0200,
        .len  = 2U,
        .name = "BrightLevel"
    },
    {
        .addr = 0x0202,
        .len  = 1U,
        .name = "Language"
    },
    {
        .addr = 0x0203,
        .len  = 1U,
        .name = "Themes"
    },
    {
        .addr = 0x0204,
        .len  = 2U,
        .name = "FuelCalibration"
    },

    /* 车辆信息 */
    {
        .addr = 0x0206,
        .len  = 17U,
        .name = "VIN"
    },                                                      /* 17B > 4B, 必须在普通区 */
    {
        .addr = 0x0217,
        .len  = 1U,
        .name = "OdoClearTimes"
    },
    {
        .addr = 0x0218,
        .len  = 4U,
        .name = "EOLDate"
    },
    {
        .addr = 0x021C,
        .len  = 4U,
        .name = "LastAfterSaleDate"
    },

    /* 刷写/诊断 */
    {
        .addr = 0x0220,
        .len  = 4U,
        .name = "LastDownloadDate"
    },
    {
        .addr = 0x0224,
        .len  = 4U,
        .name = "LastProgDate"
    },
    {
        .addr = 0x0228,
        .len  = 35U,
        .name = "DTC"
    }                                                       /* 35B > 4B, 必须在普通区 */
};

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

/* NVM处理线程 (周期轮询 tx_process) */
static void sv_server_nvm_task(void *argument);

/* 命令处理: 命令队列 → BSP读写 → 结果队列 */
static void sv_server_nvm_tx_process(void);

/* 地址判定与映射 */
static sv_bool_t sv_server_nvm_is_durable_addr(sv_uint32_t addr);
static sv_uint32_t sv_server_nvm_logical_to_phys(sv_uint32_t logical_addr);

/* 参数查找 */
static sv_bool_t sv_server_nvm_find_param(sv_uint32_t addr,
                                          s_nvm_param_t **param);

/* ======================================================================
 * ╔═══════════════════════════════════════════════════════════════════╗
 * ║ 耐久写磨损均衡算法                                                  ║
 * ║                                                                    ║
 * ║ 槽位格式 (9字节):                                                   ║
 * ║   Byte 0~3: 写入序号 (uint32_t, 小端) — 单调递增的计数器           ║
 * ║   Byte 4~7: 数据值   (uint32_t, 小端) — 实际存储的数据              ║
 * ║   Byte 8:   CRC8校验   (对前8字节计算)                              ║
 * ║                                                                    ║
 * ║ 耐久参数物理布局: 每个参数分配 CYCLE × SLOT_SIZE 字节                ║
 * ║   param[N].物理基址 = DURABLE_PHYS_START + N × CYCLE × SLOT_SIZE   ║
 * ║                                                                    ║
 * ║ 写流程: write_index++ → slot = index % CYCLE → 拼装 → 写入          ║
 * ║ 读流程: 扫描全部槽位 → CRC校验 → 找write_index最大有效者             ║
 * ╚═══════════════════════════════════════════════════════════════════╝
 * ====================================================================== */

/**
 * @brief CRC8 校验计算 (多项式 x^8 + x^2 + x + 1 = 0x07)
 * @note 此函数仅供本文件内部使用
 */
static sv_uint8_t sv_server_nvm_crc8(const sv_uint8_t *data, sv_uint32_t len)
{
    sv_uint8_t  crc   = 0x00U;
    sv_uint32_t i;
    sv_uint8_t  j;

    for (i = 0U; i < len; i++) {
        crc ^= data[i];

        for (j = 0U; j < 8U; j++) {
            if ((crc & 0x80U) != 0U) {
                crc = (sv_uint8_t)((crc << 1U) ^ SV_SERVER_CRC8_POLY);
            } else {
                crc = (sv_uint8_t)(crc << 1U);
            }
        }
    }

    return crc;
}

/**
 * @brief 计算耐久参数的物理基址
 * @note 此函数仅供本文件内部使用
 * @note 物理基址 = dur_index × CYCLE × SLOT_SIZE (耐久区从物理地址0开始)
 */
static sv_uint32_t sv_server_nvm_durable_base_addr(s_nvm_param_t *param)
{
    return (sv_uint32_t)param->dur_index
           * SV_SERVER_DURABLE_CYCLE
           * SV_SERVER_DURABLE_SLOT_SIZE;
}

/**
 * @brief 耐久读算法: 扫描全部槽位, CRC校验, 找最新数据
 * @note 此函数仅供本文件内部使用
 */
static sv_nvm_err_t sv_server_nvm_durable_read(s_nvm_param_t *param,
                                                sv_uint8_t *data)
{
    sv_uint32_t base_addr;
    sv_uint8_t  slot_buf[SV_SERVER_DURABLE_SLOT_SIZE];
    sv_uint32_t max_index = 0U;
    sv_uint32_t best_slot = 0U;
    sv_bool_t   found     = SV_FALSE;
    sv_nvm_err_t rtnCode;
    sv_uint8_t   i;

    /* ① 参数检查: 耐久数据最大 4 字节 */
    if (param->len > SV_SERVER_DURABLE_DATA_MAX_SIZE) {
        return SV_NVM_ERROR_PARAM;
    }

    base_addr = sv_server_nvm_durable_base_addr(param);

    /* ② 扫描所有 CYCLE 个槽位 */
    for (i = 0U; i < (sv_uint8_t)SV_SERVER_DURABLE_CYCLE; i++) {
        sv_uint32_t slot_addr;
        sv_uint32_t slot_index;
        sv_uint8_t  crc_val;

        slot_addr = base_addr + (sv_uint32_t)i * SV_SERVER_DURABLE_SLOT_SIZE;

        rtnCode = sv_bsp_nvm_read(slot_addr, slot_buf,
                                   SV_SERVER_DURABLE_SLOT_SIZE);
        if (rtnCode != SV_NVM_OK) {
            continue;
        }

        /* CRC8 校验 (前 8 字节) */
        crc_val = sv_server_nvm_crc8(slot_buf, 8U);
        if (crc_val != slot_buf[8U]) {
            continue;
        }

        /* 解析写入序号 (字节 0~3, 小端) */
        slot_index = (sv_uint32_t)slot_buf[0U]
                   | ((sv_uint32_t)slot_buf[1U] << 8U)
                   | ((sv_uint32_t)slot_buf[2U] << 16U)
                   | ((sv_uint32_t)slot_buf[3U] << 24U);

        if ((slot_index > max_index)
            && (slot_index <= SV_SERVER_DURABLE_INDEX_MAX)) {
            max_index = slot_index;
            best_slot = i;
            found     = SV_TRUE;
        }
    }

    /* ③ 返回结果 */
    if (found == SV_TRUE) {
        sv_uint32_t slot_addr = base_addr
                              + (sv_uint32_t)best_slot
                              * SV_SERVER_DURABLE_SLOT_SIZE;

        rtnCode = sv_bsp_nvm_read(slot_addr, slot_buf,
                                   SV_SERVER_DURABLE_SLOT_SIZE);
        if (rtnCode != SV_NVM_OK) {
            return SV_NVM_ERROR_READ_FAILED;
        }

        (void)memcpy(data, &slot_buf[4U], param->len);
        param->write_index = max_index + 1U;
        return SV_NVM_OK;
    }

    /* 首次使用: 全 0xFF (未写入过), 返回全 0 */
    (void)memset(data, 0, param->len);
    param->write_index = 0U;
    return SV_NVM_OK;
}

/**
 * @brief 耐久写算法: 序号递增 → 槽位轮转 → CRC8 → 写入
 * @note 此函数仅供本文件内部使用
 */
static sv_nvm_err_t sv_server_nvm_durable_write(s_nvm_param_t *param,
                                                 const sv_uint8_t *data)
{
    sv_uint32_t base_addr;
    sv_uint32_t slot_index;
    sv_uint32_t slot_addr;
    sv_uint8_t  slot_buf[SV_SERVER_DURABLE_SLOT_SIZE];
    sv_uint32_t   wr_index;
    sv_nvm_err_t  rtnCode;

    /* ① 参数检查 */
    if (param->len > SV_SERVER_DURABLE_DATA_MAX_SIZE) {
        return SV_NVM_ERROR_PARAM;
    }

    base_addr = sv_server_nvm_durable_base_addr(param);

    /* ② 写入序号递增 + 槽位轮转 */
    wr_index   = param->write_index;
    slot_index = wr_index % SV_SERVER_DURABLE_CYCLE;
    slot_addr  = base_addr + slot_index * SV_SERVER_DURABLE_SLOT_SIZE;

    /* ③ 拼装槽位数据: index(4B,小端) + data(4B) + CRC8(1B) */
    slot_buf[0U] = (sv_uint8_t)(wr_index & 0xFFU);
    slot_buf[1U] = (sv_uint8_t)((wr_index >> 8U) & 0xFFU);
    slot_buf[2U] = (sv_uint8_t)((wr_index >> 16U) & 0xFFU);
    slot_buf[3U] = (sv_uint8_t)((wr_index >> 24U) & 0xFFU);

    (void)memcpy(&slot_buf[4U], data, param->len);
    /* 数据不足 4 字节时, 剩余部分填 0 (避免 CRC8 使用未初始化值) */
    if (param->len < SV_SERVER_DURABLE_DATA_MAX_SIZE) {
        (void)memset(&slot_buf[4U + param->len], 0,
                      SV_SERVER_DURABLE_DATA_MAX_SIZE - param->len);
    }

    slot_buf[8U] = sv_server_nvm_crc8(slot_buf, 8U);

    /* ④ 通过 BSP 层写入物理地址 */
    rtnCode = sv_bsp_nvm_write(slot_addr, slot_buf,
                                SV_SERVER_DURABLE_SLOT_SIZE);
    if (rtnCode != SV_NVM_OK) {
        return rtnCode;
    }

    /* ⑤ 写入序号递增 */
    param->write_index = wr_index + 1U;

    return SV_NVM_OK;
}

/* ======================================================================
 * 私有函数实现 (Private Functions)
 * ====================================================================== */

/**
 * @brief 判断逻辑地址是否在耐久区
 * @param addr 逻辑地址
 * @return SV_TRUE:在耐久区, SV_FALSE:在普通区
 * @note 此函数仅供本文件内部使用
 */
static sv_bool_t sv_server_nvm_is_durable_addr(sv_uint32_t addr)
{
    if (addr < s_nvm_var.s_durable_zone_size) {
        return SV_TRUE;
    }
    return SV_FALSE;
}

/**
 * @brief 普通区逻辑地址 → 物理地址
 * @note 物理地址 = 普通区偏移 + (逻辑地址 - 耐久区大小)
 * @note 此函数仅供本文件内部使用
 */
static sv_uint32_t sv_server_nvm_logical_to_phys(sv_uint32_t logical_addr)
{
    return s_nvm_var.s_nondurable_offset + (logical_addr - s_nvm_var.s_durable_zone_size);
}

/**
 * @brief 根据逻辑地址查找参数注册表
 * @param addr  逻辑地址
 * @param param 输出参数指针
 * @return SV_TRUE:找到, SV_FALSE:未找到
 * @note 此函数仅供本文件内部使用
 */
static sv_bool_t sv_server_nvm_find_param(sv_uint32_t addr,
                                          s_nvm_param_t **param)
{
    sv_uint8_t i;

    for (i = 0U; i < s_nvm_var.s_param_count; i++) {
        if ((s_nvm_var.s_param_list[i].in_use == SV_TRUE)
            && (s_nvm_var.s_param_list[i].addr == addr)) {
            *param = &s_nvm_var.s_param_list[i];
            return SV_TRUE;
        }
    }

    return SV_FALSE;
}

/**
 * @brief 命令处理: 从命令队列取命令 → 执行 BSP 读写 → 直接上报结果
 * @note 非阻塞, 无命令直接返回
 * @note 读/写指令完成后均直接把结果发送到结果队列
 */
static void sv_server_nvm_tx_process(void)
{
    s_nvm_param_t *param;
    sv_nvm_err_t   rtnCode;
    sv_uint8_t     retryCnt;

    /* 从命令队列取一条命令 (非阻塞) */
    if (sv_queue_recv(s_nvm_var.s_nvm_cfg_queue, &s_nvm_var.s_nvm_shared.cmd,
                      sizeof(s_nvm_var.s_nvm_shared.cmd)) != SV_OS_OK) {
        return;   /* 队列空, 无命令 */
    }

    /* 初始化结果结构体 */
    (void)memset(&s_nvm_var.s_nvm_shared.result, 0, sizeof(s_nvm_var.s_nvm_shared.result));
    s_nvm_var.s_nvm_shared.result.addr = s_nvm_var.s_nvm_shared.cmd.addr;

    /* 查找参数注册表 → 参数不存在不重试, 直接上报失败结果 */
    if (sv_server_nvm_find_param(s_nvm_var.s_nvm_shared.cmd.addr, &param) == SV_FALSE) {
        s_nvm_var.s_nvm_shared.result.rtn_code = SV_NVM_ERROR_PARAM_NOT_FOUND;
        (void)sv_queue_send(s_nvm_var.s_nvm_result_queue, &s_nvm_var.s_nvm_shared.result,
                            sizeof(s_nvm_var.s_nvm_shared.result));
        return;
    }

    s_nvm_var.s_nvm_shared.result.len = param->len;

    /* 防越界: 参数长度不得超过结果缓冲区上限, 直接上报失败 */
    if (param->len > SV_NVM_CMD_DATA_MAX) {
        s_nvm_var.s_nvm_shared.result.rtn_code = SV_NVM_ERROR_PARAM;
        (void)sv_queue_send(s_nvm_var.s_nvm_result_queue, &s_nvm_var.s_nvm_shared.result,
                            sizeof(s_nvm_var.s_nvm_shared.result));
        return;
    }

    /* 执行操作, 失败最多重试2次 (含首次共3次) */
    rtnCode = SV_NVM_ERROR_RETRY_EXHAUSTED;
    for (retryCnt = 0U; retryCnt < SV_SERVER_NVM_RETRY_MAX; retryCnt++) {
        if (param->is_durable == SV_TRUE) {
            /* ── 耐久区路径 ── */
            if (s_nvm_var.s_nvm_shared.cmd.cmd_type == SV_NVM_CMD_READ) {
                rtnCode = sv_server_nvm_durable_read(param,
                                                    s_nvm_var.s_nvm_shared.result.data);
            } else {
                rtnCode = sv_server_nvm_durable_write(param,
                                                     s_nvm_var.s_nvm_shared.cmd.data);
            }
        } else {
            /* ── 普通区路径 ── */
            sv_uint32_t phys_addr =
                sv_server_nvm_logical_to_phys(s_nvm_var.s_nvm_shared.cmd.addr);

            if (s_nvm_var.s_nvm_shared.cmd.cmd_type == SV_NVM_CMD_READ) {
                rtnCode = sv_bsp_nvm_read(phys_addr,
                                         s_nvm_var.s_nvm_shared.result.data,
                                         param->len);
            } else {
                rtnCode = sv_bsp_nvm_write(phys_addr,
                                          s_nvm_var.s_nvm_shared.cmd.data,
                                          param->len);
            }
        }

        /* 成功则跳出重试循环 */
        if (rtnCode == SV_NVM_OK) {
            break;
        }
    }

    s_nvm_var.s_nvm_shared.result.rtn_code = rtnCode;

    /* 直接把结果发送到结果队列 (读/写指令完成后统一上报) */
    (void)sv_queue_send(s_nvm_var.s_nvm_result_queue, &s_nvm_var.s_nvm_shared.result,
                        sizeof(s_nvm_var.s_nvm_shared.result));
}

/**
 * @brief NVM处理线程入口
 * @note 周期轮询 tx_process, 命令处理完成后直接上报结果
 * @note 此函数仅供本文件内部使用
 */
static void sv_server_nvm_task(void *argument)
{
    (void)argument;

    for (;;) {
        /* 处理一条命令并直接上报结果 */
        sv_server_nvm_tx_process();

        /* 轮询周期兜底, 防止占满 CPU */
        sv_os_delay_ms(SV_SERVER_NVM_QUEUE_TIMEOUT_MS);
    }
}

/* ======================================================================
 * 公共函数实现 (Public Functions)
 * @note 以下接口为函数框架 (TDO: 待实现), 仅保证接口可用与调用链完整
 * ====================================================================== */

/**
 * @brief 获取仪表默认 NVM 参数配置
 * @return 默认配置指针 (静态 const 数据, 不可修改)
 * @note 首次调用时缓存到静态变量
 */
const sv_server_nvm_default_cfg_t *sv_server_nvm_get_default_cfg(void)
{
    if (s_nvm_var.s_default_cfg_ready == SV_FALSE) {
        (void)memset(&s_nvm_var.s_default_cfg, 0, sizeof(s_nvm_var.s_default_cfg));
        s_nvm_var.s_default_cfg.durable_zone_size = SV_SERVER_NVM_DURABLE_ZONE_SIZE;
        s_nvm_var.s_default_cfg.param_count =
            (sv_uint8_t)(sizeof(s_default_params) / sizeof(s_default_params[0]));
        s_nvm_var.s_default_cfg.params            = s_default_params;
        s_nvm_var.s_default_cfg_ready             = SV_TRUE;
    }
    return &s_nvm_var.s_default_cfg;
}

/**
 * @brief 服务层NVM初始化 (一步完成: BSP硬件 + 参数注册表 + 队列 + NVM线程)
 * @param cfg 仪表参数配置 (输入: 参数列表)
 * @return SV_NVM_OK:成功, 其他:失败
 * @note 创建双队列(命令配置队列 + 结果队列) + 创建 NVM 处理线程
 *       NVM 线程内周期调用 tx_process, 命令处理完成后直接上报结果
 */
sv_nvm_err_t sv_server_nvm_init(const sv_server_nvm_default_cfg_t *cfg)
{
    sv_nvm_err_t rtnCode  = SV_NVM_OK;
    sv_uint8_t   i;
    sv_bool_t    bspInited   = SV_FALSE;
    sv_bool_t    cfgQCreated = SV_FALSE;
    sv_bool_t    resQCreated = SV_FALSE;

    /* ① 参数检查 */
    if ((cfg == SV_NULL) || (cfg->params == SV_NULL)
        || (cfg->param_count == 0U)) {
        return SV_NVM_ERROR_PARAM;
    }

    /* 检查是否已初始化 */
    if (s_nvm_var.s_server_nvm_initialized == SV_TRUE) {
        return SV_NVM_OK;
    }

    /* ② 初始化 BSP 层 */
    rtnCode = sv_bsp_nvm_init();
    if (rtnCode != SV_NVM_OK) {
        return SV_NVM_ERROR_HARDWARE;
    }
    bspInited = SV_TRUE;

    /* ③ 获取并缓存板级信息 */
    s_nvm_var.s_board_total_size  = sv_bsp_nvm_get_default_cfg()->nvm.total_size;
    s_nvm_var.s_durable_zone_size = cfg->durable_zone_size;

    /* ④ 解析参数表: 自动判定耐久区/普通区, 分配 dur_index */
    s_nvm_var.s_param_count   = 0U;
    s_nvm_var.s_durable_count = 0U;
    (void)memset(s_nvm_var.s_param_list, 0, sizeof(s_nvm_var.s_param_list));

    for (i = 0U; i < cfg->param_count; i++) {
        s_nvm_var.s_param_list[s_nvm_var.s_param_count].addr        = cfg->params[i].addr;
        s_nvm_var.s_param_list[s_nvm_var.s_param_count].len         = cfg->params[i].len;
        s_nvm_var.s_param_list[s_nvm_var.s_param_count].name        = cfg->params[i].name;
        s_nvm_var.s_param_list[s_nvm_var.s_param_count].is_durable  =
            sv_server_nvm_is_durable_addr(cfg->params[i].addr);
        s_nvm_var.s_param_list[s_nvm_var.s_param_count].write_index = 0U;
        s_nvm_var.s_param_list[s_nvm_var.s_param_count].in_use      = SV_TRUE;

        if (s_nvm_var.s_param_list[s_nvm_var.s_param_count].is_durable == SV_TRUE) {
            s_nvm_var.s_param_list[s_nvm_var.s_param_count].dur_index = s_nvm_var.s_durable_count;
            s_nvm_var.s_durable_count++;
        } else {
            s_nvm_var.s_param_list[s_nvm_var.s_param_count].dur_index = 0U;
        }

        s_nvm_var.s_param_count++;
    }

    /* 计算普通区物理偏移 = 耐久参数实际占用物理空间 */
    s_nvm_var.s_nondurable_offset = (sv_uint32_t)s_nvm_var.s_durable_count
                        * SV_SERVER_DURABLE_CYCLE
                        * SV_SERVER_DURABLE_SLOT_SIZE;

    /* ⑤ 创建双队列 */
    {
        sv_queue_cfg_t q_cfg;
        (void)memset(&q_cfg, 0, sizeof(q_cfg));
        q_cfg.name      = "NvmCfgQ";
        q_cfg.msg_size  = sizeof(sv_nvm_cmd_cfg_t);
        q_cfg.max_msgs  = SV_SERVER_NVM_CFG_QUEUE_LENGTH;
        s_nvm_var.s_nvm_cfg_queue = sv_queue_create(&q_cfg);
    }
    if (s_nvm_var.s_nvm_cfg_queue.handle == SV_NULL) {
        rtnCode = SV_NVM_ERROR_NO_MEMORY;
        goto init_fail;
    }
    cfgQCreated = SV_TRUE;

    {
        sv_queue_cfg_t q_cfg;
        (void)memset(&q_cfg, 0, sizeof(q_cfg));
        q_cfg.name      = "NvmResQ";
        q_cfg.msg_size  = sizeof(sv_server_nvm_result_t);
        q_cfg.max_msgs  = SV_SERVER_NVM_RESULT_QUEUE_LENGTH;
        s_nvm_var.s_nvm_result_queue = sv_queue_create(&q_cfg);
    }
    if (s_nvm_var.s_nvm_result_queue.handle == SV_NULL) {
        rtnCode = SV_NVM_ERROR_NO_MEMORY;
        goto init_fail;
    }
    resQCreated = SV_TRUE;

    /* ⑥ 创建 NVM 处理线程 (周期轮询 tx_process) */
    {
        sv_thread_cfg_t t_cfg;
        (void)memset(&t_cfg, 0, sizeof(t_cfg));
        t_cfg.name        = "NvmSvr";
        t_cfg.stack_size  = SV_SERVER_NVM_TASK_STACK_SIZE;
        t_cfg.priority    = SV_SERVER_NVM_TASK_PRIORITY;
        t_cfg.entry       = sv_server_nvm_task;
        t_cfg.arg         = SV_NULL;
        s_nvm_var.s_nvm_task_handle = sv_thread_create(&t_cfg);
    }
    if (s_nvm_var.s_nvm_task_handle.handle == SV_NULL) {
        rtnCode = SV_NVM_ERROR_NO_MEMORY;
        goto init_fail;
    }
    (void)sv_thread_startup(s_nvm_var.s_nvm_task_handle);

    /* ⑦ 标记初始化成功 */
    s_nvm_var.s_server_nvm_initialized = SV_TRUE;

    SV_LOG_INFO("[INFO] [NVM] sv_server_nvm_init: OK (param=%d durable=%d)",
                s_nvm_var.s_param_count, s_nvm_var.s_durable_count);

    return SV_NVM_OK;

init_fail:
    /* 模块内部失败逆序清理 */
    if (s_nvm_var.s_nvm_result_queue.handle != SV_NULL) {
        (void)sv_queue_delete(s_nvm_var.s_nvm_result_queue);
        s_nvm_var.s_nvm_result_queue.handle = SV_NULL;
    }
    if (s_nvm_var.s_nvm_cfg_queue.handle != SV_NULL) {
        (void)sv_queue_delete(s_nvm_var.s_nvm_cfg_queue);
        s_nvm_var.s_nvm_cfg_queue.handle = SV_NULL;
    }
    if (bspInited == SV_TRUE) {
        (void)sv_bsp_nvm_deinit();
    }
    return rtnCode;
}

/**
 * @brief 服务层NVM反初始化 (删NVM线程 + 删双队列 + 调BSP deinit)
 * @return SV_NVM_OK:成功
 */
sv_nvm_err_t sv_server_nvm_deinit(void)
{
    /* ① 删除 NVM 处理线程 */
    if (s_nvm_var.s_nvm_task_handle.handle != SV_NULL) {
        (void)sv_thread_delete(s_nvm_var.s_nvm_task_handle);
        s_nvm_var.s_nvm_task_handle.handle = SV_NULL;
    }

    /* ② 删除结果队列 */
    if (s_nvm_var.s_nvm_result_queue.handle != SV_NULL) {
        (void)sv_queue_delete(s_nvm_var.s_nvm_result_queue);
        s_nvm_var.s_nvm_result_queue.handle = SV_NULL;
    }

    /* ③ 删除命令配置队列 */
    if (s_nvm_var.s_nvm_cfg_queue.handle != SV_NULL) {
        (void)sv_queue_delete(s_nvm_var.s_nvm_cfg_queue);
        s_nvm_var.s_nvm_cfg_queue.handle = SV_NULL;
    }

    /* ④ 调用 BSP 层反初始化 */
    if (s_nvm_var.s_server_nvm_initialized == SV_TRUE) {
        (void)sv_bsp_nvm_deinit();
    }

    /* ⑤ 清空状态 */
    s_nvm_var.s_server_nvm_initialized = SV_FALSE;
    s_nvm_var.s_param_count            = 0U;
    s_nvm_var.s_durable_count          = 0U;
    s_nvm_var.s_board_total_size       = 0U;
    s_nvm_var.s_durable_zone_size      = 0U;
    s_nvm_var.s_nondurable_offset      = 0U;

    return SV_NVM_OK;
}

/**
 * @brief 向参数表新增一行 (显式注册)
 * @param addr 逻辑地址 (输入)
 * @param len  数据长度
 * @param name 参数名 (调试用, 可为NULL)
 * @return SV_NVM_OK:成功, SV_NVM_ERROR_NO_MEMORY:表满
 * @note 地址已存在则仅更新 name
 * @note 自动判定耐久区/普通区 (逻辑地址 < durable_zone_size 为耐久区)
 */
sv_nvm_err_t sv_server_nvm_param_add(sv_uint32_t addr,
    sv_uint32_t len, const char *name)
{
    sv_uint8_t i;

    if (s_nvm_var.s_server_nvm_initialized != SV_TRUE) {
        return SV_NVM_ERROR_NOT_INIT;
    }

    /* 地址已存在 → 仅更新 name */
    for (i = 0U; i < s_nvm_var.s_param_count; i++) {
        if ((s_nvm_var.s_param_list[i].in_use == SV_TRUE)
            && (s_nvm_var.s_param_list[i].addr == addr)) {
            s_nvm_var.s_param_list[i].name = name;
            return SV_NVM_OK;
        }
    }

    /* 表满 */
    if (s_nvm_var.s_param_count >= SV_SERVER_NVM_PARAM_MAX) {
        return SV_NVM_ERROR_NO_MEMORY;
    }

    /* 插入新条目 */
    s_nvm_var.s_param_list[s_nvm_var.s_param_count].addr        = addr;
    s_nvm_var.s_param_list[s_nvm_var.s_param_count].len         = len;
    s_nvm_var.s_param_list[s_nvm_var.s_param_count].name        = name;
    s_nvm_var.s_param_list[s_nvm_var.s_param_count].is_durable  =
        sv_server_nvm_is_durable_addr(addr);
    s_nvm_var.s_param_list[s_nvm_var.s_param_count].write_index = 0U;
    s_nvm_var.s_param_list[s_nvm_var.s_param_count].in_use      = SV_TRUE;

    if (s_nvm_var.s_param_list[s_nvm_var.s_param_count].is_durable == SV_TRUE) {
        s_nvm_var.s_param_list[s_nvm_var.s_param_count].dur_index = s_nvm_var.s_durable_count;
        s_nvm_var.s_durable_count++;
    } else {
        s_nvm_var.s_param_list[s_nvm_var.s_param_count].dur_index = 0U;
    }

    s_nvm_var.s_param_count++;
    return SV_NVM_OK;
}

/**
 * @brief 从参数表删除一行
 * @param addr 逻辑地址 (输入)
 * @return SV_NVM_OK:成功, SV_NVM_ERROR_PARAM_NOT_FOUND:地址不存在
 * @note 仅从注册表移除 (in_use=FALSE), 不擦除 NVM 物理数据
 */
sv_nvm_err_t sv_server_nvm_param_remove(sv_uint32_t addr)
{
    sv_uint8_t i;

    if (s_nvm_var.s_server_nvm_initialized != SV_TRUE) {
        return SV_NVM_ERROR_NOT_INIT;
    }

    for (i = 0U; i < s_nvm_var.s_param_count; i++) {
        if ((s_nvm_var.s_param_list[i].in_use == SV_TRUE)
            && (s_nvm_var.s_param_list[i].addr == addr)) {
            s_nvm_var.s_param_list[i].in_use = SV_FALSE;
            return SV_NVM_OK;
        }
    }

    return SV_NVM_ERROR_PARAM_NOT_FOUND;
}

/**
 * @brief 发送NVM命令 (非阻塞, 立即返回)
 * @param cmd 命令结构体指针 (输入: addr/data/cmd_type)
 * @note cmd->data 读操作传 SV_NULL, 写操作传待写数据指针
 * @return SV_NVM_OK:命令入队成功, 其他:失败
 */
sv_nvm_err_t sv_server_nvm_send_cmd(const sv_server_nvm_cmd_t *cmd)
{
    sv_nvm_cmd_cfg_t  queue_cmd;
    s_nvm_param_t    *param;

    /* ① 参数检查 */
    if (cmd == SV_NULL) {
        return SV_NVM_ERROR_PARAM;
    }

    /* ② 状态检查 */
    if (s_nvm_var.s_server_nvm_initialized != SV_TRUE) {
        return SV_NVM_ERROR_NOT_INIT;
    }

    /* ③ 组装命令: 统一填到 struct 再入队 (队列元素类型不变) */
    (void)memset(&queue_cmd, 0, sizeof(queue_cmd));
    queue_cmd.cmd_type = cmd->cmd_type;
    queue_cmd.addr     = cmd->addr;

    /* ④ 写操作: 查参数表获取 len, 拷贝数据 (读操作跳过, data不使用) */
    if ((cmd->cmd_type == SV_NVM_CMD_WRITE) && (cmd->data != SV_NULL)) {
        if (sv_server_nvm_find_param(cmd->addr, &param) == SV_FALSE) {
            return SV_NVM_ERROR_PARAM_NOT_FOUND;
        }
        /* 防越界: 参数长度不得超过命令缓冲区上限 */
        if (param->len > SV_NVM_CMD_DATA_MAX) {
            return SV_NVM_ERROR_PARAM;
        }
        (void)memcpy(queue_cmd.data, cmd->data, param->len);
    }

    /* ⑤ 入队 (非阻塞, 队列满立即返回) */
    if (sv_queue_send(s_nvm_var.s_nvm_cfg_queue, &queue_cmd, sizeof(queue_cmd)) != SV_OS_OK) {
        return SV_NVM_ERROR_QUEUE_FULL;
    }

    return SV_NVM_OK;
}

/**
 * @brief 从NVM服务读取结果消息 (非阻塞, 立即返回)
 * @param result 结果结构体指针 (输出: addr/len/data, 与 sv_server_io_in_result_t 风格类似)
 * @return SV_NVM_OK:取到最终结果, SV_NVM_ERROR:暂无结果(队列空)
 */
sv_nvm_err_t sv_server_nvm_read_msg(sv_server_nvm_result_t *result)
{
    if (result == SV_NULL) {
        return SV_NVM_ERROR_PARAM;
    }
    if (s_nvm_var.s_server_nvm_initialized != SV_TRUE) {
        return SV_NVM_ERROR_NOT_INIT;
    }

    if (sv_queue_recv(s_nvm_var.s_nvm_result_queue, result, sizeof(*result)) == SV_OS_OK) {
        return SV_NVM_OK;
    }
    return SV_NVM_ERROR;
}
