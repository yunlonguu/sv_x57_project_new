#ifndef  _SV_MID_KEY_H_
#define   _SV_MID_KEY_H_

#include <stdint.h>


#ifdef _SV_MID_KEY_C_
    #define EXTERN_SV_MID_KEY
#else
    #define EXTERN_SV_MID_KEY  extern 
#endif
#
#define  SV_KEY_OK_TYPE_IO                              2
#define  SV_KEY_UP_TYPE_IO                              4
#define  SV_KEY_DOWN_TYPE_IO                            3
#define  SV_KEY_MODE_TYPE_IO                            1
#define  SV_KEY_TYPE_IO_MAX                             4

#define SV_KEY_LOOP_TICK_PERIED                         5
#define SV_KEY_SHORT_TICK                               250
#define SV_KEY_LONG_TICK                                1000
#define SV_KEY_REPEAD_LONG_TICK                         200
#define SV_KEY_FILTE_TICK                               50

/** @brief 按键事件编码位 (sv_key_get_key_val() 返回值使用) */
#define SV_KEY_SHORT_PUSH                               0x0100U
#define SV_KEY_LONG_PUSH                                0x0200U
#define SV_KEY_REPEAT_PUSH                              0x0400U
#define SV_KEY_CONNECT_SHORT_PUSH                       0x0800U

/* 按键 IO 的读取由用户通过 sv_key_set_io_get_callback() 提供, 模块内不再直接访问 GPIO */
typedef uint8_t (*sv_key_io_get_cb_t)(uint8_t io_id);
typedef enum{
  e_key_type_advile=0,
  e_key_short_ok=1,
  e_key_long_ok=2,
  e_key_short_up=3,
  e_key_long_up=4,
  e_key_short_down=5,
  e_key_long_down=6,
  e_key_short_mode=7,
  
  e_key_long_repeat_up=8,
  e_key_long_repeat_dowm=9,
  e_key_long_repeat_ok=10,
  e_key_long_repeat_mode=11,
  e_key_Long_mode=12,
  e_key_connect_short_ok = 13,///<连续双击
  e_key_connect_short_mode = 14,///<连续双击
  e_key_type_max,
}e_key_type;
typedef enum
{
  e_key_advile=0,
  e_key_short=1,
  e_key_long=2,
}e_key_long_or_short;

typedef enum
{
	eIndex_key_up=0,
	eIndex_key_down=1,
	eIndex_key_mode=2,
	eIndex_key_ok=3,
	eIndex_key_max=4,
}sv_key_index_t;

typedef enum 
{
	eKey_Evt_ShortPush=0,
	eKey_Evt_LongPush=1,
	eKey_Evt_LongPushRepeat=2,
	eKey_Evt_Err=3,
	eKey_Evt_Max=4,
}sv_key_evt_t;

typedef struct
{
	sv_key_index_t  KeyType;
	sv_key_evt_t	KeyEvent;
	
}sv_key_msg_t;

/**
 * @brief 初始化按键模块
 * @param[in] peried 外部调用按键扫描的周期 (ms); 内部把 ms 阈值换算成周期数
 * @note  需先通过 sv_key_set_io_get_callback() 注册 IO 读取回调, 否则按键电平恒为 0。
 */
EXTERN_SV_MID_KEY void sv_bsp_key_init(unsigned int peried);

/**
 * @brief 配置按键 IO 为输入方向
 * @note  仅设置方向; 上下拉配置与电平读取由用户负责 (见 sv_key_set_io_get_callback)。
 */
EXTERN_SV_MID_KEY void sv_key_io_cfg(void);

/**
 * @brief 获取最近一次按键事件的编码值
 * @param[in] key_type 按键事件类型
 * @return 事件编码 (按键事件与键位掩码的组合); 无事件返回 0
 */
EXTERN_SV_MID_KEY unsigned int  sv_key_get_key_val(e_key_type key_type);

/**
 * @brief 执行一次按键扫描并返回当前事件
 * @return 当前按键事件 (e_key_type); 无事件返回 e_key_type_advile
 * @note  需按固定周期调用, 周期与 sv_bsp_key_init() 的 peried 保持一致。
 */
EXTERN_SV_MID_KEY e_key_type sv_key_get_key_type(void);

/**
 * @brief 注册按键 IO 电平读取回调
 * @param[in] cb 回调函数; 传 NULL 表示未注册 (读取返回 0)
 * @note  由用户在板级/应用层实现, 模块内部不再直接访问 GPIO。
 */
EXTERN_SV_MID_KEY void sv_key_set_io_get_callback(sv_key_io_get_cb_t cb);

#endif