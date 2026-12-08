/**
 * @file sv_bsp_nvm.h
 * @brief BSP层 NVM 接口声明 (多设备并列初始化, 统一物理地址空间, 透明路由到上层)
 * @date 2026-06-08
 */

#ifndef SV_BSP_NVM_H
#define SV_BSP_NVM_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */

#include "common_typedefs.h"
#include "common_nvm.h"
#include "bsp_common_nvm.h"
#include "sv_bsp_nvm_cfg.h"
#include "hal_i2c.h"
#include "hal_uart.h"

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */

#define EXTERN_SV_BSP_NVM extern

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/* 注: BSP 层类型 (sv_bsp_nvm_dev_cfg_t / sv_bsp_nvm_default_cfg_t /
 *     sv_bsp_nvm_pin_item_t / sv_bsp_nvm_pin_map_t) 与板级容量宏
 *     (SV_BSP_NVM_MAX_DEVICES / BSP_NVM_AT24Cxx_TOTAL_SIZE / PAGE_SIZE)
 *     已上移至 bsp_common_nvm.h; 型号/类型/通信方式等公共类型见 common_nvm.h,
 *     本文件不再重复定义。 */

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

/**
 * @brief 获取通用 NVM 默认配置表
 * @return 默认配置指针 (板载 NVM 参数 + 扩展NVM 参数)
 * @note 板载 NVM 为单一设备(不支持多片并行), 型号/容量/页大小见返回值的 nvm 字段
 */
EXTERN_SV_BSP_NVM const sv_bsp_nvm_default_cfg_t *
    sv_bsp_nvm_get_default_cfg(void);

/**
 * @brief BSP层NVM初始化 (板载型号/通信方式由 BSP 内部 s_bsp_nvm_default_cfg 决定)
 * @return SV_NVM_OK: 全部设备初始化成功, 其他:失败
 * @note 内部: 先初始化 扩展NVM (内存超 EEPROM 时自动路由)
 *       再根据 s_nvm_def_cfg.model 初始化对应 NVM (AT24C08/AT24C16)
 *       任一失败则逆序清理当前模块内部已初始化的资源
 */
EXTERN_SV_BSP_NVM sv_nvm_err_t sv_bsp_nvm_init(void);

/**
 * @brief BSP层NVM反初始化
 * @return SV_NVM_OK:成功
 */
EXTERN_SV_BSP_NVM sv_nvm_err_t sv_bsp_nvm_deinit(void);

/**
 * @brief 读取NVM数据 (统一物理地址, 内部自动路由到对应设备)
 * @param addr 统一物理地址 (输入)
 * @param data 数据缓冲区 (输出)
 * @param len  读取长度 (输入)
 * @return SV_NVM_OK:成功, 其他:失败
 */
EXTERN_SV_BSP_NVM sv_nvm_err_t sv_bsp_nvm_read(sv_uint32_t addr,
                                                sv_uint8_t *data, sv_uint32_t len);

/**
 * @brief 写入NVM数据 (统一物理地址, 内部自动路由到对应设备)
 * @param addr 统一物理地址 (输入)
 * @param data 数据缓冲区 (输入)
 * @param len  写入长度 (输入)
 * @return SV_NVM_OK:成功, 其他:失败
 */
EXTERN_SV_BSP_NVM sv_nvm_err_t sv_bsp_nvm_write(sv_uint32_t addr,
                                                 const sv_uint8_t *data, sv_uint32_t len);

/**
 * @brief 擦除NVM区域 (仅 扩展NVM 有效, 自动路由)
 * @param addr 统一物理地址
 * @param len  擦除长度
 * @return SV_NVM_OK:成功, SV_NVM_ERROR_NOT_SUPPORTED:目标设备不支持擦除
 */
EXTERN_SV_BSP_NVM sv_nvm_err_t sv_bsp_nvm_erase(sv_uint32_t addr, sv_uint32_t len);




#ifdef __cplusplus
}
#endif

#endif /* SV_BSP_NVM_H */
