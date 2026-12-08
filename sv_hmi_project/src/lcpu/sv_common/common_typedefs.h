/**
 * @file common_typedefs.h
 * @brief 通用类型定义(所有模块统一使用)
 * @date 2026-01-14
 */

#ifndef COMMON_TYPEDEFS_H
#define COMMON_TYPEDEFS_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================
 * 基础整数类型定义 (Basic Integer Types)
 * ====================================================================== */

#ifndef sv_int8_t
typedef signed char sv_int8_t;
#endif 

#ifndef sv_uint8_t
typedef unsigned char sv_uint8_t;
#endif 

#ifndef sv_vint8_t
typedef volatile signed char sv_vint8_t;
#endif 

#ifndef sv_vuint8_t
typedef volatile unsigned char sv_vuint8_t;
#endif 


#ifndef sv_int16_t
typedef signed short sv_int16_t;
#endif

#ifndef sv_uint16_t
typedef unsigned short sv_uint16_t;
#endif

#ifndef sv_vint16_t
typedef volatile signed short sv_vint16_t;
#endif

#ifndef sv_vuint16_t
typedef volatile unsigned short sv_vuint16_t;
#endif


#ifndef sv_int32_t
typedef signed int sv_int32_t;
#endif

#ifndef sv_uint32_t
typedef unsigned int sv_uint32_t;
#endif

#ifndef sv_vint32_t
typedef volatile signed int sv_vint32_t;
#endif

#ifndef sv_vuint32_t
typedef volatile unsigned int sv_vuint32_t;
#endif

#ifndef sv_int64_t
typedef signed long long sv_int64_t;
#endif

#ifndef sv_uint64_t
typedef unsigned long long sv_uint64_t;
#endif



/* ======================================================================
 * 布尔类型定义 (Boolean Type)
 * ====================================================================== */

#ifndef sv_bool_t
typedef bool sv_bool_t;
#endif

#ifndef sv_vbool_t
typedef volatile bool sv_vbool_t;
#endif

#ifndef SV_TRUE
#define SV_TRUE     1
#endif

#ifndef SV_FALSE
#define SV_FALSE    0
#endif


/* ======================================================================
 * 指针和大小类型 (Pointer and Size Types)
 * ====================================================================== */

#ifndef SV_NULL
#define SV_NULL     ((void *)0)
#endif

#ifndef sv_size_t
typedef unsigned int sv_size_t;
#endif

#ifndef sv_ptr_t
typedef void* sv_ptr_t;
#endif


/* ======================================================================
 * 函数指针类型 (Function Pointer Types)
 * ====================================================================== */

#ifndef sv_pfnvoid_t
typedef void (*sv_pfnvoid_t)(void);
#endif


/* ======================================================================
 * 时间相关类型 (Time Related Types)
 * ====================================================================== */

#ifndef sv_tick_t
typedef unsigned int sv_tick_t;
#endif
#ifndef sv_time_t
typedef unsigned int sv_time_t;
#endif


/* ======================================================================
 * 错误码类型 (Error Code Type)
 * ====================================================================== */

/**
 * @brief 基础错误码 (范围: -1 ~ -99)
 * @note 各模块函数统一使用此枚举返回通用错误状态
 */
#ifndef sv_err_t
typedef enum {
    SV_OK               = 0,      /* 操作成功             */
    SV_ERROR            = -1,     /* 通用错误             */
    SV_ERROR_TIMEOUT    = -2,     /* 超时错误             */
    SV_ERROR_PARAM      = -3,     /* 参数错误             */
    SV_ERROR_NOT_SUPPORTED = -4,  /* 不支持的操作         */
    SV_ERROR_BUSY       = -5,     /* 设备忙               */
    SV_ERROR_NO_MEMORY  = -6      /* 内存不足             */
} sv_err_t;
#endif


/* ======================================================================
 * 扩展类型定义 (Extended Type Definitions)
 * ====================================================================== */

#ifndef SV_PNULL
#define SV_PNULL ((void *)0)
#endif

#ifndef sv_base_t
typedef unsigned long int sv_base_t;
#endif

#ifndef sv_timerid_t
typedef unsigned char sv_timerid_t;
#endif

#ifndef sv_timer_delay_t
typedef unsigned int sv_timer_delay_t;
#endif


/* ======================================================================
 * 标准 C 兼容宏 (Standard C Compatibility Macros)
 * ====================================================================== */

#ifndef NULL
#define NULL 0
#endif

#ifndef PNULL
#define PNULL ((void *)0)
#endif

#ifndef FALSE
#define FALSE 0
#endif

#ifndef TRUE
#define TRUE 1
#endif

#ifndef YES
#define YES 1
#endif

#ifndef NO
#define NO 0
#endif

#ifndef BIT_OUT
#define BIT_OUT 0
#endif

#ifndef BIT_IN
#define BIT_IN 1
#endif

#ifndef false
#define false 0
#endif

#ifndef true
#define true 1
#endif

#ifndef FAIL
#define FAIL 0
#endif

/* 57x SDK register.h 定义了 SUCCESS 枚举, 此处不再定义同名宏 */

#ifndef SAD
#define SAD(A, B) (((A) > (B)) ? (A - B) : (B - A))
#endif


/* ======================================================================
 * 字节/位操作宏 (Byte and Bit Manipulation Macros)
 * ====================================================================== */

#include <stdint.h>

/* 获取一个字的高位和低位字节 */
#define WORD_LO(xxx) ((uint8_t)((uint16_t)(xxx) & 0x00FF))
#define WORD_HI(xxx) ((uint8_t)((uint16_t)(xxx) >> 8))

/* 按字节索引访问多字节变量 */
#define BYTE0(dwTemp) (*(char *)(&dwTemp))
#define BYTE1(dwTemp) (*((char *)(&dwTemp) + 1))
#define BYTE2(dwTemp) (*((char *)(&dwTemp) + 2))
#define BYTE3(dwTemp) (*((char *)(&dwTemp) + 3))

/* 设置字节的某个位（bit 从 0 开始） */
#define setBitValue(x, k, value) \
  (x) = ((value > 0) ? ((x) | (((uint32_t)1) << ((k) - 0))) : ((x) & ~(((uint32_t)1) << ((k) - 0))))

/* 读取字节的某个位（bit 从 0 开始） */
#define getBitValue(x, k, value) (value) = ((x >> ((k) - 0)) & 1)

/* 获取字节 a 的 fromBit 到 toBit 位的值 */
#define getBitMap(a, fromBit, toBit, b) ((b) = (((a) >> (fromBit)) & ((0x01) << ((toBit) + (fromBit) - 1))))

/* 清零字节的 fromBit 到 toBit 位 */
#define clearBitMap(var, fromBit, toBit) (var) = ((var) & ~(((0x1 << ((toBit) + 1 - (fromBit))) - 1) << (fromBit)))

/* 设置字节的 fromBit 到 toBit 位为指定值 */
#define setBitMap(var, fromBit, toBit, val) \
  (var) = ((var) & ~(((0x1 << ((toBit) + 1 - (fromBit))) - 1) << (fromBit))) | ((val) << (fromBit + 0))

/* 比较字节 a 和字节 b 的某个 bit 的值 */
#define cmpBitValue(a, b, bit) ((((a) >> bit) & 0x01) == (((b) >> bit) & 0x01) ? 0 : 1)

/* 获取变量的字节/字指针 */
#define B_PTR(var) ((uint8_t *)(void *)&(var))
#define W_PTR(var) ((uint16_t *)(void *)&(var))


/* ======================================================================
 * ADC 滤波结构 (ADC Filter Structure)
 * ====================================================================== */

typedef struct {
    unsigned int uiMax;
    unsigned int uiMin;
    unsigned int uiResult;
    unsigned int uiFinalResult;
    unsigned char ucUpdated;
    unsigned char ucAdCounter;
    unsigned char ucAdFilterSampleNum;
} sv_adc_filter_bank_t;


/* ======================================================================
 * CAN 总线相关类型 (CAN Bus Related Types)
 * ====================================================================== */

typedef struct sv_can_msg {
    sv_uint32_t ID;
    sv_uint8_t DLC;
    sv_uint8_t IDE;
    sv_uint8_t RTR;
    sv_uint8_t Data[8];
    sv_uint16_t TimeStamp;
} sv_can20_msg_t;

typedef struct sv_can_msg_list {
    sv_uint32_t ID;
    sv_uint8_t IDE;
    sv_uint8_t RTR;
    sv_uint8_t DLC;
    sv_uint32_t PERIOD;
} sv_can_msg_list_t;


/* ======================================================================
 * 弱符号与断言 (Weak Symbol & Assert)
 * ====================================================================== */

/** @brief 弱符号宏 — 允许用户在外部用同名函数重写默认空实现 */
#ifndef SV_WEAK
#define SV_WEAK   __attribute__((weak))
#endif

/** @brief 断言宏 — 条件为假则死循环（嵌入式调试用途） */
#ifndef SV_ASSERT
#define SV_ASSERT(expr)  \
    do { \
        if (!(expr)) { \
            while (1); \
        } \
    } while (0)
#endif

/* ======================================================================
 * 存储修饰符 (Storage Modifiers)
 * ====================================================================== */

#define sv_local    static
#define sv_const    const
#define sv_extern   extern
#define sv_import   extern
#define sv_export   extern


/* ======================================================================
 * 标准C类型兼容性定义 (Standard C Type Compatibility)
 * ====================================================================== */

/* 为了兼容标准库,保留标准类型名 */

#include <stddef.h>


#ifdef __cplusplus
}
#endif

#endif /* COMMON_TYPEDEFS_H */
