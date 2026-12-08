/**
 * @file sever_common_nvm.h
 * @brief NVM Server 层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-06-03
 * @note 原无前缀公共类型与宏已按命名规范迁至通用层 common_nvm.h
 *       (板级容量宏 BSP_NVM_* 归 bsp_common_nvm.h),
 *       本文件保留 Server 层专属 (sv_server_*) 类型
 */

#ifndef SEVER_COMMON_NVM_H
#define SEVER_COMMON_NVM_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
#include "common_nvm.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_SEVER_COMMON_NVM extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief 仪表单个 NVM 参数定义
 * @note 用户只需指定"什么数据"和"存哪里", 耐久策略由地址空间自动判定
 */
typedef struct {
    sv_uint32_t          addr;               /* 逻辑地址 (用户视角)        */
    sv_uint32_t          len;                /* 数据长度                   */
    const char          *name;               /* 参数名 (调试用, 可为NULL)   */
} sv_server_nvm_param_item_t;

/**
 * @brief 仪表 NVM 完整配置 (用户统一传此结构体)
 */
typedef struct {
    sv_uint32_t                     durable_zone_size; /* 耐久区逻辑地址空间(字节)     */
    sv_uint8_t                      param_count;       /* 参数个数                    */
    const sv_server_nvm_param_item_t *params;           /* 参数数组指针                 */
} sv_server_nvm_default_cfg_t;

/**
 * @brief NVM命令结构体 (App→Server 发送接口参数)
 * @note data 为数据指针: 写操作传待写数据指针, 读操作传 SV_NULL 不使用
 */
typedef struct {
    sv_uint32_t          addr;       /* 逻辑地址                  */
    const sv_uint8_t    *data;       /* 写入数据指针 (读操作传SV_NULL) */
    sv_nvm_cmd_type_t    cmd_type;   /* 命令类型: 读/写            */
} sv_server_nvm_cmd_t;

/**
 * @brief NVM结果结构体 (Server→App队列元素: NVM线程最终结果)
 * @note Server 层专属类型, 由 sv_server_nvm_read_msg() 返回给 App
 */
typedef struct {
    sv_nvm_err_t      rtn_code;              /* 错误码                    */
    sv_uint32_t       addr;                  /* 对应操作的地址           */
    sv_uint32_t       len;                   /* 数据长度                 */
    sv_uint8_t        data[SV_NVM_CMD_DATA_MAX];  /* 读回数据(读操作) */
} sv_server_nvm_result_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* SEVER_COMMON_NVM_H */
