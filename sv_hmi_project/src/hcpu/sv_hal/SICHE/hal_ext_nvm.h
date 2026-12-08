/**
 * @file hal_ext_nvm.h
 * @brief HAL层 NVM 扩展NVM 接口声明
 * @date 2026-06-11
 * @note 扩展NVM: init/read/write/erase/get_property
 *       EEPROM 已分离为独立 HAL 模块: hal_nvm_at24c08.h / hal_nvm_at24c16.h
 * @note 此文件仅供 扩展NVM 使用, 包含此文件即包含 common_nvm.h 错误码定义
 */

#ifndef HAL_EXT_NVM_H
#define HAL_EXT_NVM_H

#include "common_typedefs.h"
#include "common_nvm.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */
/* ======================================================================
 * ╔═══════════════════════════════════════════════════════════════════╗
 * ║ 扩展NVM 接口 (init / read / write / erase / get_property)        ║
 * ╚═══════════════════════════════════════════════════════════════════╝
 * ====================================================================== */

/**
 * @brief 初始化 HAL 层 扩展NVM (获取 扩展NVM 存储设备属性)
 * @return SV_NVM_OK:成功, 其他:失败
 */
sv_nvm_err_t sv_hal_ext_nvm_init(void);

/**
 * @brief 反初始化 HAL 层 扩展NVM
 * @return SV_NVM_OK:成功
 */
sv_nvm_err_t sv_hal_ext_nvm_deinit(void);

/**
 * @brief 从 扩展NVM 存储设备读取数据
 * @param addr 存储设备地址 (绝对地址) (输入)
 * @param data 数据缓冲区 (输出)
 * @param len  读取长度(字节) (输入)
 * @return SV_NVM_OK:成功, 其他:失败
 */
sv_nvm_err_t sv_hal_ext_nvm_read(sv_uint32_t addr, sv_uint8_t *data, sv_uint32_t len);

/**
 * @brief 向 扩展NVM 存储设备写入数据
 * @param addr 存储设备地址 (绝对地址) (输入)
 * @param data 数据缓冲区 (输入)
 * @param len  写入长度(字节) (输入)
 * @return SV_NVM_OK:成功, 其他:失败
 * @note 写入前需先擦除目标区域
 */
sv_nvm_err_t sv_hal_ext_nvm_write(sv_uint32_t addr, const sv_uint8_t *data, sv_uint32_t len);

/**
 * @brief 擦除 扩展NVM 存储设备区域
 * @param addr 擦除起始地址 (绝对地址) (输入)
 * @param len  擦除长度(字节) (输入)
 * @return SV_NVM_OK:成功, 其他:失败
 */
sv_nvm_err_t sv_hal_ext_nvm_erase(sv_uint32_t addr, sv_uint32_t len);

/**
 * @brief 查询 扩展NVM 存储设备属性
 * @param id    属性ID (输入)
 * @param value 属性值 (输出)
 * @return SV_NVM_OK:成功, 其他:失败
 */
sv_nvm_err_t sv_hal_ext_nvm_get_property(sv_nvm_property_id_t id, sv_uint32_t *value);

#ifdef __cplusplus
}
#endif

#endif /* HAL_EXT_NVM_H */
