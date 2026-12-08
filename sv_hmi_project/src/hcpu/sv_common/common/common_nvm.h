/**
 * @file common_nvm.h
 * @brief NVM(非易失性存储器) 通用层公共定义 (宏/导出宏/类型/函数声明)
 * @date 2026-09-28
 * @note 本文件只定义与芯片无关的 NVM 公共类型(错误码 / 属性ID / 命令类型 /
 *       型号 / 类型 / 通信方式 / 总线配置 / 设备信息 / 命令结构),
 *       各层 (HAL/BSP/Server/App) 统一复用;
 *       其中 sv_nvm_bus_cfg_t 的成员为各 HAL 总线配置结构体, 故本文件直接引用
 *       hal_common_i2c/spi/uart.h (这三者仅依赖 common_* 层, 无循环包含)
 */

#ifndef COMMON_NVM_H
#define COMMON_NVM_H

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "common_typedefs.h"
/* NVM 通信总线配置的成员类型 (跨层共享的 HAL 层总线配置) */
#include "hal_common_i2c.h"     /* sv_hal_i2c_config_t  */
#include "hal_common_spi.h"     /* sv_hal_spi_config_t  */
#include "hal_common_uart.h"    /* sv_hal_uart_config_t */

/* ======================================================================
 * 宏定义 (Macro Definitions)
 * ====================================================================== */
#define EXTERN_SV_COMMON_NVM extern

#define SV_NVM_CMD_DATA_MAX         64        /* 单个命令最大数据长度(页大小对齐) */

/* ======================================================================
 * 类型定义 (Type Definitions)
 * ====================================================================== */

/**
 * @brief NVM模块错误码 (范围: -100 ~ -199)
 */
typedef enum {
    SV_NVM_OK                     = 0,       /* 操作成功                 */
    SV_NVM_ERROR                  = -100,    /* 通用错误                 */
    SV_NVM_ERROR_TIMEOUT          = -101,    /* 超时错误                 */
    SV_NVM_ERROR_PARAM            = -102,    /* 参数错误                 */
    SV_NVM_ERROR_NOT_INIT         = -103,    /* 未初始化                 */
    SV_NVM_ERROR_HARDWARE         = -104,    /* 硬件错误                 */
    SV_NVM_ERROR_ADDR_OUT_RANGE   = -105,    /* 地址超出NVM范围          */
    SV_NVM_ERROR_WRITE_FAILED     = -106,    /* 写入失败                 */
    SV_NVM_ERROR_ERASE_FAILED     = -107,    /* 擦除失败                 */
    SV_NVM_ERROR_READ_FAILED      = -108,    /* 读取失败                 */
    SV_NVM_ERROR_QUEUE_FULL       = -109,    /* 命令队列满               */
    SV_NVM_ERROR_QUEUE_TIMEOUT    = -110,    /* 队列操作超时             */
    SV_NVM_ERROR_RETRY_EXHAUSTED  = -111,    /* 重试次数耗尽             */
    SV_NVM_ERROR_NOT_SUPPORTED    = -112,    /* 不支持的设备/操作        */
    SV_NVM_ERROR_CONFIG_INVALID   = -113,    /* 配置无效(NVM型号不支持)  */
    SV_NVM_ERROR_NO_MEMORY        = -114,    /* 内存不足 (注册表满)      */
    SV_NVM_ERROR_PARAM_NOT_FOUND  = -115     /* 参数地址不在注册表       */
} sv_nvm_err_t;

/**
 * @brief NVM属性ID (查询 扩展NVM 参数)
 */
typedef enum {
    SV_NVM_PROPERTY_TOTAL_SIZE    = 0,       /* 总容量(字节)             */
    SV_NVM_PROPERTY_PAGE_SIZE     = 1,       /* 页大小(字节)             */
    SV_NVM_PROPERTY_SECTOR_SIZE   = 2        /* 扇区大小(字节)           */
} sv_nvm_property_id_t;

/**
 * @brief NVM命令类型 (仅读/写)
 */
typedef enum {
    SV_NVM_CMD_READ               = 0,       /* 读操作                   */
    SV_NVM_CMD_WRITE              = 1        /* 写操作                   */
} sv_nvm_cmd_type_t;

/**
 * @brief NVM 芯片型号枚举 (每型号唯一, 用于设备位掩码的位索引)
 * @note 跨层共享类型, 统一在公共层定义 (BSP/Server 均引用)
 */
typedef enum {
    SV_NVM_MODEL_AT24C08    = 0,   /* AT24C08 EEPROM  (1KB, I2C)       */
    SV_NVM_MODEL_AT24C16    = 1,   /* AT24C16 EEPROM  (2KB, I2C)       */
    SV_NVM_MODEL_NONE       = 2,   /* 无 NVM 芯片                       */
    SV_NVM_MODEL_MAX
} sv_nvm_model_t;

/**
 * @brief NVM 类型枚举 (板载 / 扩展)
 */
typedef enum {
    SV_NVM_TYPE_ONBOARD  = 0,           /* 板载 NVM (EEPROM)              */
    SV_NVM_TYPE_EXT      = 1            /* 扩展 NVM (MCU内部Flash)        */
} sv_nvm_type_t;

/**
 * @brief NVM 通信方式枚举
 */
typedef enum {
    SV_NVM_COMM_I2C      = 0,           /* I2C 通信                       */
    SV_NVM_COMM_SPI      = 1,           /* SPI 通信                       */
    SV_NVM_COMM_UART     = 2            /* UART 通信                      */
} sv_nvm_comm_t;

/**
 * @brief NVM 通信总线配置共用体 (跨层共享)
 * @note 三个成员互斥, 由"标签"字段决定哪个生效 (标签见使用方的 comm 字段,
 *       如 sv_bsp_nvm_dev_cfg_t.comm):
 *         comm == SV_NVM_COMM_I2C  → i2c
 *         comm == SV_NVM_COMM_SPI  → spi
 *         comm == SV_NVM_COMM_UART → uart
 * @note 初始化时只允许指定其中一个成员(共用体约束, 多写会编译报错),
 *       未指定成员按位为0, 读取未生效成员属逻辑错误
 * @note 换总线只需改 comm + 初始化对应成员, 使用方结构体无需增删字段
 */
typedef union {
    sv_hal_i2c_config_t     i2c;        /* I2C  总线配置 (comm==I2C  时有效) */
    sv_hal_spi_config_t     spi;        /* SPI  总线配置 (comm==SPI  时有效) */
    sv_hal_uart_config_t    uart;       /* UART 总线配置 (comm==UART 时有效) */
} sv_nvm_bus_cfg_t;

/* 注: MCU 扩展NVM 设备配置结构体属 BSP 层类型 (sv_bsp_ext_nvm_cfg_t),
 *     定义见 bsp_common_nvm.h, 本文件不再定义。 */

/**
 * @brief NVM命令结构体 (App→Server队列元素)
 * @note 去掉 len/fail_action/retry_max: Server 层根据参数表自动判定 len
 *       耐久策略由地址空间自动判定, 不需用户传参
 */
typedef struct {
    sv_nvm_cmd_type_t    cmd_type;           /* 命令类型: 读/写           */
    sv_uint32_t          addr;               /* 逻辑地址                  */
    sv_uint8_t           data[SV_NVM_CMD_DATA_MAX]; /* 写入数据(写操作用) */
} sv_nvm_cmd_cfg_t;

/* ======================================================================
 * 函数声明 (Function Declarations)
 * ====================================================================== */

#ifdef __cplusplus
}
#endif

#endif /* COMMON_NVM_H */
