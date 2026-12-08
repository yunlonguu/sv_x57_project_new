/**
 * @file hal_ext_nvm.c
 * @brief HAL层 NVM 扩展NVM 实现
 * @date 2026-06-11
 * @note 扩展NVM: ROM API 直接操作, 当前为stub版本
 */

#include "hal_ext_nvm.h"
#include "common_typedefs.h"
#include "common_log.h"

/* ======================================================================
 * 公共函数实现 (Public Functions)
 * ====================================================================== */

sv_nvm_err_t sv_hal_ext_nvm_init(void)
{
    /* TODO: 实现 扩展NVM HAL 初始化 */
    return SV_NVM_OK;
}

sv_nvm_err_t sv_hal_ext_nvm_deinit(void)
{
    /* TODO: 实现 扩展NVM HAL 反初始化 */
    return SV_NVM_OK;
}

sv_nvm_err_t sv_hal_ext_nvm_read(sv_uint32_t addr, sv_uint8_t *data, sv_uint32_t len)
{
    /* TODO: 实现 扩展NVM 读取 */
    (void)addr; (void)data; (void)len;
    return SV_NVM_OK;
}

sv_nvm_err_t sv_hal_ext_nvm_write(sv_uint32_t addr, const sv_uint8_t *data, sv_uint32_t len)
{
    /* TODO: 实现 扩展NVM 写入 */
    (void)addr; (void)data; (void)len;
    return SV_NVM_OK;
}

sv_nvm_err_t sv_hal_ext_nvm_erase(sv_uint32_t addr, sv_uint32_t len)
{
    /* TODO: 实现 扩展NVM 擦除 */
    (void)addr; (void)len;
    return SV_NVM_OK;
}

sv_nvm_err_t sv_hal_ext_nvm_get_property(sv_nvm_property_id_t id, sv_uint32_t *value)
{
    /* TODO: 实现 扩展NVM 属性查询 */
    (void)id; (void)value;
    return SV_NVM_ERROR_PARAM;
}
