/**
 * @file sv_server_nvm.h
 * @brief NVM服务层接口声明 (单一设备 + 地址自动判定耐久写 + 队列管理 + NVM线程)
 * @date 2026-06-08
 * @note 初始化一步完成: init(cfg) 自动完成 BSP硬件 + 参数注册表 + 队列 + NVM线程
 *       Server 层根据逻辑地址自动判定耐久写 (地址 < 耐久区大小 → 耐久, 否则普通)
 *       用户不需要知道设备类型、不需要声明 is_durable
 */

#ifndef SV_SERVER_NVM_H
#define SV_SERVER_NVM_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */

#include "sv_os.h"
#include "common_typedefs.h"
#include "sever_common_nvm.h"
#include "sv_bsp_nvm_cfg.h"
#include "sv_bsp_nvm.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */

#define EXTERN_SV_SERVER_NVM                 extern

#define SV_SERVER_NVM_CFG_QUEUE_LENGTH       10             /* 命令配置队列长度         */
#define SV_SERVER_NVM_RESULT_QUEUE_LENGTH    10             /* 结果队列长度             */
#define SV_SERVER_NVM_TASK_PRIORITY          8U             /* NVM线程优先级            */
#define SV_SERVER_NVM_TASK_STACK_SIZE        1024U          /* NVM线程栈大小            */
#define SV_SERVER_NVM_QUEUE_TIMEOUT_MS       100U           /* 队列接收超时(ms)         */

/**
 * @brief 耐久写逻辑地址空间大小 (Server层算法配置)
 * @note 逻辑地址 0 ~ DURABLE_ZONE_SIZE-1 为耐久区, ≥ DURABLE_ZONE_SIZE 为普通区
 *       Server 层根据此阈值自动判定是否启用磨损均衡算法
 */
#define SV_SERVER_NVM_DURABLE_ZONE_SIZE   512               /* 耐久区逻辑地址空间(字节) */

/* 耐久写每个槽位的数据格式: index(4B) + data(4B) + crc8(1B) = 9字节 */
#define SV_SERVER_DURABLE_SLOT_SIZE       9U

/** @brief 耐久写单个槽位中数据字段的最大长度 (index占4B, data占4B, CRC8占1B) */
#define SV_SERVER_DURABLE_DATA_MAX_SIZE   4U

/* CRC8 多项式 (x^8 + x^2 + x + 1) */
#define SV_SERVER_CRC8_POLY              0x07U

/* ===== 耐久写磨损均衡配置 (Server 层管理, BSP 层不涉及) ===== */

/** @brief 耐久写轮询槽位数 (每个参数轮转到不同物理槽位, 均摊磨损) */
#define SV_SERVER_DURABLE_CYCLE           8

/** @brief 参数注册表最大条目数 (静态数组上限) */
#define SV_SERVER_NVM_PARAM_MAX           32U

/** @brief 耐久写序号最大值 (超过视为无效) */
#define SV_SERVER_DURABLE_INDEX_MAX       0xFFFFFFFEU

/** @brief 操作失败最大重试次数 (含首次执行, 即最多执行3次) */
#define SV_SERVER_NVM_RETRY_MAX           3U

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: Server 层类型 (sv_server_nvm_param_item_t / sv_server_nvm_default_cfg_t /
 *     sv_server_nvm_cmd_t / sv_server_nvm_result_t) 已下移至 sever_common_nvm.h,
 *     本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 获取仪表默认 NVM 参数配置
 * @return 默认配置指针 (静态 const 数据, 不可修改)
 * @note 返回值指向 Server 层内部的 const 数组
 */
EXTERN_SV_SERVER_NVM const sv_server_nvm_default_cfg_t *sv_server_nvm_get_default_cfg(void);

/**
 * @brief 服务层NVM初始化 (一步完成: BSP硬件 + 参数注册表 + 队列 + NVM线程)
 * @param cfg 仪表参数配置 (输入: 参数列表)
 * @return SV_NVM_OK:成功, 其他:失败
 */
EXTERN_SV_SERVER_NVM sv_nvm_err_t sv_server_nvm_init(const sv_server_nvm_default_cfg_t *cfg);

/**
 * @brief 服务层NVM反初始化 (删NVM线程 + 删双队列 + 调BSP deinit)
 * @return SV_NVM_OK:成功
 */
EXTERN_SV_SERVER_NVM sv_nvm_err_t sv_server_nvm_deinit(void);

/* === 参数表管理接口 (动态增删) === */

/**
 * @brief 向参数表新增一行 (显式注册)
 * @param addr 逻辑地址 (输入)
 * @param len  数据长度
 * @param name 参数名 (调试用, 可为NULL)
 * @return SV_NVM_OK:成功, SV_NVM_ERROR_NO_MEMORY:表满
 */
EXTERN_SV_SERVER_NVM sv_nvm_err_t sv_server_nvm_param_add(sv_uint32_t addr,
    sv_uint32_t len, const char *name);

/**
 * @brief 从参数表删除一行
 * @param addr 逻辑地址 (输入)
 * @return SV_NVM_OK:成功, SV_NVM_ERROR_PARAM_NOT_FOUND:地址不存在
 */
EXTERN_SV_SERVER_NVM sv_nvm_err_t sv_server_nvm_param_remove(sv_uint32_t addr);

/* === App侧调用接口 (异步非阻塞, 通过队列通信) === */

/**
 * @brief 发送NVM命令 (非阻塞, 立即返回)
 * @param cmd 命令结构体指针 (输入: addr/data/cmd_type)
 * @note cmd->data 读操作传 SV_NULL, 写操作传待写数据指针
 * @return SV_NVM_OK:命令入队成功, SV_NVM_ERROR_QUEUE_FULL:配置队列满, SV_NVM_ERROR_PARAM_NOT_FOUND:参数未注册
 */
EXTERN_SV_SERVER_NVM sv_nvm_err_t sv_server_nvm_send_cmd(const sv_server_nvm_cmd_t *cmd);

/**
 * @brief 从NVM服务读取结果消息 (非阻塞, 立即返回)
 * @param result 结果结构体指针 (输出: addr/len/data, 与 sv_server_io_in_result_t 风格类似)
 * @return SV_NVM_OK:取到最终结果, SV_NVM_ERROR:暂无结果(队列空)
 */
EXTERN_SV_SERVER_NVM sv_nvm_err_t sv_server_nvm_read_msg(sv_server_nvm_result_t *result);

#ifdef __cplusplus
}
#endif

#endif /* SV_SERVER_NVM_H */
