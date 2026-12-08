#define _SV_MID_KEY_C_

#include <stdbool.h>

#include <rtthread.h>

#include "sv_mid_key.h"
#include "sv_key_lib.h"

/** @brief tick 差值 (处理无符号回绕) */
#define SV_KEY_TICK_SPAN(cur, old)      ((uint32_t)((cur) - (old)))

/** @brief 按键索引消抖次数 (连续 N 次一致才确认) */
#define SV_KEY_FILTER_CNT               3U

#ifndef TRUE
#define TRUE                            1
#endif
#ifndef FALSE
#define FALSE                           0
#endif

typedef struct{
    bool        Cti_flag;///<连续按键标志
    uint32_t    Oti_Ctick;///<上一次的时间
}sv_Cti_t;
typedef struct{
    uint8_t        Cti_flag;///<长按按键标志
    uint32_t    Oti_Ctick;///<上一次的时间
}sv_Long_Cti_t;
sv_Cti_t Cti[SV_KEY_TYPE_IO_MAX] = {0};
sv_Long_Cti_t Long_Cti[SV_KEY_TYPE_IO_MAX] = {0};


uint16_t keyIo[SV_KEY_TYPE_IO_MAX]={
  SV_KEY_OK_TYPE_IO,
  SV_KEY_UP_TYPE_IO,
  SV_KEY_DOWN_TYPE_IO,
  SV_KEY_MODE_TYPE_IO,
};
/** @brief 按键 IO 电平读取回调 (由用户注册; NULL 表示未注册) */
static sv_key_io_get_cb_t s_io_get_cb = NULL;

void sv_key_set_io_get_callback(sv_key_io_get_cb_t cb)
{
    s_io_get_cb = cb;
}

void sv_key_io_cfg(void)
{
    /* 按键 IO 的方向与上下拉由用户在板级/应用层配置 (如 app_io_in),
       本模块不再直接访问 GPIO。 */
}
uint8_t sv_get_key_io_stat(uint8_t ioDx)
{
    if(s_io_get_cb != NULL)
    {
        return s_io_get_cb(ioDx);
    }

    return 0U;
}

/**
 * @brief 扫描当前按下的按键索引
 * @return 按键索引(eIndex_key_*); 0xFF 表示无按键
 */
static uint8_t sv_bsp_key_getIndex(void)
{
    if (sv_get_key_io_stat(SV_KEY_UP_TYPE_IO) != 0U)
    {
        return (uint8_t)eIndex_key_up;
    }
    if (sv_get_key_io_stat(SV_KEY_DOWN_TYPE_IO) != 0U)
    {
        return (uint8_t)eIndex_key_down;
    }
    if (sv_get_key_io_stat(SV_KEY_MODE_TYPE_IO) != 0U)
    {
        return (uint8_t)eIndex_key_mode;
    }
    if (sv_get_key_io_stat(SV_KEY_OK_TYPE_IO) != 0U)
    {
        return (uint8_t)eIndex_key_ok;
    }

    return 0xFFU;
}

/**
 * @brief 按键索引消抖
 * @param[in] raw 本次原始索引
 * @return 消抖后的索引; 0xFF 表示抖动中或无按键
 */
static uint8_t sv_get_key_filter_fun(uint8_t raw)
{
    static uint8_t last_raw = 0xFFU;
    static uint8_t same_cnt = 0U;

    if (raw == last_raw)
    {
        if (same_cnt < SV_KEY_FILTER_CNT)
        {
            same_cnt++;
        }
    }
    else
    {
        last_raw = raw;
        same_cnt = 0U;
    }

    return (same_cnt >= SV_KEY_FILTER_CNT) ? raw : 0xFFU;
}

sv_key_t 	Key1;
sv_key_cfg_t 	Key1Cfg;

sv_key_t 	Key2;
sv_key_cfg_t 	Key2Cfg;

sv_key_t 	Key3;
sv_key_cfg_t 	Key3Cfg;

sv_key_t 	Key4;
sv_key_cfg_t 	Key4Cfg;

sv_key_index_t KeyNew=0xFF;


void sv_bsp_key_start(void)
{

}

void sv_bsp_key_stop(void)
{

}



void sv_bsp_key_process(void)
{
    static uint8_t KeyOld=0;
    static uint8_t KeyflagOld=0;
    
    KeyNew=sv_get_key_filter_fun(sv_bsp_key_getIndex());
    if(KeyNew!=0xFF)
    {

            if(KeyOld==0xFF)
            {
                KeyOld=KeyNew;
            }
            else
            {
                if(KeyNew!=KeyOld)
                {
                    KeyNew=KeyOld;
                }
            }
    
            if(KeyNew==eIndex_key_up)
            {
                sv_key_task(&Key1,&Key1Cfg,1);
                sv_key_task(&Key2,&Key2Cfg,0);
                sv_key_task(&Key3,&Key3Cfg,0);
                sv_key_task(&Key4,&Key4Cfg,0);
            }
            else if(KeyNew==eIndex_key_down )
            {
                sv_key_task(&Key1,&Key1Cfg,0);
                sv_key_task(&Key2,&Key2Cfg,1);
                sv_key_task(&Key3,&Key3Cfg,0);
                sv_key_task(&Key4,&Key4Cfg,0);
            }
            else if(KeyNew==eIndex_key_mode )
            {
                sv_key_task(&Key1,&Key1Cfg,0);
                sv_key_task(&Key2,&Key2Cfg,0);
                sv_key_task(&Key3,&Key3Cfg,1);
                sv_key_task(&Key4,&Key4Cfg,0);
            }
            else if(KeyNew==eIndex_key_ok)
            {
                sv_key_task(&Key1,&Key1Cfg,0);
                sv_key_task(&Key2,&Key2Cfg,0);
                sv_key_task(&Key3,&Key3Cfg,0);
                sv_key_task(&Key4,&Key4Cfg,1);
            }
            else
            {
                sv_key_task(&Key1,&Key1Cfg,0);
                sv_key_task(&Key2,&Key2Cfg,0);
                sv_key_task(&Key3,&Key3Cfg,0);
                sv_key_task(&Key4,&Key4Cfg,0);
            }
    }
    else
    {
    
        KeyOld=0xFF;
        sv_key_task(&Key1,&Key1Cfg,0);
        sv_key_task(&Key2,&Key2Cfg,0);
        sv_key_task(&Key3,&Key3Cfg,0);
        sv_key_task(&Key4,&Key4Cfg,0);
    }
        
}

static e_key_type key_stat = e_key_type_advile;
static void bsp_key_up_shortPushProcess(void)
{
        key_stat = e_key_short_up;
	
}
static void bsp_key_up_longPushProcess(void)
{
	key_stat = e_key_long_up;
}
static void bsp_key_up_RepeatlongPushProcess(void)
{
	key_stat = e_key_long_repeat_up;

}
static void bsp_key_up_error(void)
{
	key_stat = e_key_type_advile;
}



static void bsp_key_down_shortPushProcess(void)
{
       key_stat = e_key_short_down;
}
static void bsp_key_down_longPushProcess(void)
{
	key_stat = e_key_long_down;
}
static void bsp_key_down_RepeatlongPushProcess(void)
{
	key_stat = e_key_long_repeat_dowm;
}
static void bsp_key_down_error(void)
{
        key_stat = e_key_type_advile;
}




static void bsp_key_mode_shortPushProcess(void)
{	
    key_stat = e_key_short_mode;
}
static void bsp_key_continuous_mode_shortPushProcess(void)
{	
    key_stat = e_key_connect_short_mode;
}
static void bsp_key_mode_longPushProcess(void)
{	
        key_stat = e_key_Long_mode;
}
static void bsp_key_mode_RepeatlongPushProcess(void)
{	
        key_stat = e_key_long_repeat_mode;
}
static void bsp_key_mode_error(void)
{
	key_stat = e_key_type_advile;		
}




static void bsp_key_ok_shortPushProcess(void)
{
      key_stat = e_key_short_ok;
#if 0
        ///<双击
        uint32_t Tick;
        uint32_t Temp;
        if(0==Cti[3].Cti_flag)
        {
            Cti[3].Oti_Ctick=rt_tick_get();
            Cti[3].Cti_flag=1;
        }
        else
        {
            Tick=rt_tick_get();
            Temp=SV_KEY_TICK_SPAN(Tick,Cti[3].Oti_Ctick);
            if(Temp>100)
            {
                Cti[3].Cti_flag=0;
                Cti[3].Oti_Ctick=0;
                key_stat = e_key_connect_short_ok;
            }
            else
            {
                Cti[3].Cti_flag=0;
            }
        }
#endif
}
static void bsp_key_ok_connect_shortPushProcess(void)
{	
        uint32_t Tick;
        uint32_t Temp;
        ///<这个是判断仅一次按下时
        if(1==Cti[3].Cti_flag)
        {
            Tick=rt_tick_get();
            Temp=SV_KEY_TICK_SPAN(Tick,Cti[3].Oti_Ctick);
            if(Temp>200)
            {
                Cti[3].Cti_flag=0;
                key_stat = e_key_short_ok;
            }
            
        }
}
static void bsp_key_long_up_PushProcess(void)
{	
    uint32_t Tick;
    uint32_t Temp;
    if(1 == Long_Cti[1].Cti_flag
       ||(2 == Long_Cti[1].Cti_flag))
    {
          if(TRUE==sv_get_key_io_stat(SV_KEY_UP_TYPE_IO))
          {
              Tick=rt_tick_get();
              Temp=SV_KEY_TICK_SPAN(Tick,Long_Cti[1].Oti_Ctick);
              if(Temp>=200)
              {
                 if(1 == Long_Cti[1].Cti_flag)
                 {
                    key_stat = e_key_long_up;
                 }
                 else
                 {
                     key_stat = e_key_long_repeat_up;
                 }
                  Long_Cti[1].Oti_Ctick=Tick;
              } 
          }
          else
          {
              Long_Cti[1].Cti_flag=0;
          }
    }
}
static void bsp_key_long_down_PushProcess(void)
{	
    uint32_t Tick;
    uint32_t Temp;
    if(1 == Long_Cti[0].Cti_flag
       ||(2 == Long_Cti[0].Cti_flag))
    {
          if(TRUE==sv_get_key_io_stat(SV_KEY_DOWN_TYPE_IO))
          {
              Tick=rt_tick_get();
              Temp=SV_KEY_TICK_SPAN(Tick,Long_Cti[0].Oti_Ctick);
              if(Temp>=200)
              {
                  if(1 == Long_Cti[0].Cti_flag)
                  {
                     key_stat = e_key_long_down;
                  }
                  else
                  {
                      key_stat = e_key_long_repeat_dowm;
                  }
                  Long_Cti[0].Oti_Ctick=Tick;
              } 
          }
          else
          {
              Long_Cti[0].Cti_flag=0;
          }
    }
}
static void bsp_key_ok_longPushProcess(void)
{	
       key_stat = e_key_long_ok;
}
static void bsp_key_ok_RepeatlongPushProcess(void)
{	
       key_stat = e_key_long_repeat_ok;
}
static void bsp_key_ok_error(void)
{
        key_stat = e_key_type_advile;	
}



void sv_bsp_key_init(unsigned int peried)
{
  	sv_key_init(&Key1,&Key1Cfg);
    sv_key_init(&Key2,&Key2Cfg);
    sv_key_init(&Key3,&Key3Cfg);
	sv_key_init(&Key4,&Key4Cfg);

    Key1Cfg.uiRepeatTime=SV_KEY_REPEAD_LONG_TICK/peried;      ///<长按重复间隔 200ms (peried=10ms)
    Key1Cfg.uiMinFilterTime=SV_KEY_FILTE_TICK/peried;         ///<最小滤波 50ms
    Key1Cfg.uiShortPushTime=SV_KEY_SHORT_TICK/peried;         ///<短按 250ms
    Key1Cfg.uiLongPushTime=SV_KEY_LONG_TICK/peried;           ///<长按 1000ms
    Key1Cfg.uiErrorTime=1500;                                 ///<错误超时 15s (1500 个周期)

    Key1Cfg.ShortPushEvent=bsp_key_up_shortPushProcess;
    Key1Cfg.LongPushEvent=bsp_key_up_longPushProcess;
    Key1Cfg.RepeatPushEvent=bsp_key_up_RepeatlongPushProcess;
    Key1Cfg.ErrorEvent=bsp_key_up_error;

    Key2Cfg.uiRepeatTime=SV_KEY_REPEAD_LONG_TICK/peried;      ///<长按重复间隔 200ms (peried=10ms)
    Key2Cfg.uiMinFilterTime=SV_KEY_FILTE_TICK/peried;         ///<最小滤波 50ms
    Key2Cfg.uiShortPushTime=SV_KEY_SHORT_TICK/peried;         ///<短按 250ms
    Key2Cfg.uiLongPushTime=SV_KEY_LONG_TICK/peried;           ///<长按 1000ms
    Key2Cfg.uiErrorTime=1500;                                 ///<错误超时 15s (1500 个周期)
    Key2Cfg.ShortPushEvent=bsp_key_down_shortPushProcess;
    Key2Cfg.LongPushEvent=bsp_key_down_longPushProcess;
    Key2Cfg.RepeatPushEvent=bsp_key_down_RepeatlongPushProcess;
    Key2Cfg.ErrorEvent=bsp_key_down_error;

    Key3Cfg.uiRepeatTime=SV_KEY_REPEAD_LONG_TICK/peried;        ///<长按重复间隔 200ms (peried=10ms)
    Key3Cfg.uiMinFilterTime=SV_KEY_FILTE_TICK/peried;           ///<最小滤波 50ms
    Key3Cfg.uiShortPushTime=SV_KEY_SHORT_TICK/peried;           ///<短按 250ms (与其它键一致)
    Key3Cfg.uiLongPushTime=SV_KEY_LONG_TICK/peried;             ///<长按 1000ms
    Key3Cfg.uiContinuousShortPushTime=SV_KEY_SHORT_TICK/peried; ///<连按按下时长上限 (未启用)
    Key3Cfg.ContinuousKeyIsEnable = 0;                          ///<关闭连按: 与其它键走同一短按判定
    Key3Cfg.ContinuousCnt=2;///<连按次数 (未启用)
    Key3Cfg.uiErrorTime=1500;
    Key3Cfg.ShortPushEvent=bsp_key_mode_shortPushProcess;
    Key3Cfg.ContinuousShortPushEvent=bsp_key_continuous_mode_shortPushProcess;
    Key3Cfg.LongPushEvent=bsp_key_mode_longPushProcess;
    Key3Cfg.RepeatPushEvent=bsp_key_mode_RepeatlongPushProcess;
    Key3Cfg.ErrorEvent=bsp_key_mode_error;
    
    
    
    
    Key4Cfg.uiRepeatTime=SV_KEY_REPEAD_LONG_TICK/peried;      ///<长按重复间隔 200ms (peried=10ms)
    Key4Cfg.uiMinFilterTime=SV_KEY_FILTE_TICK/peried;         ///<最小滤波 50ms
    Key4Cfg.uiShortPushTime=SV_KEY_SHORT_TICK/peried;         ///<短按 250ms
    Key4Cfg.uiLongPushTime=SV_KEY_LONG_TICK/peried;           ///<长按 1000ms
    Key4Cfg.uiErrorTime=1500;                                 ///<错误超时 15s (1500 个周期)
    Key4Cfg.ShortPushEvent=bsp_key_ok_shortPushProcess;
    Key4Cfg.LongPushEvent=bsp_key_ok_longPushProcess;
    Key4Cfg.RepeatPushEvent=bsp_key_ok_RepeatlongPushProcess;
    Key4Cfg.ErrorEvent=bsp_key_ok_error;
    Cti[3].Cti_flag=0;
}
unsigned int  sv_key_get_key_val(e_key_type key_type)
{
  uint16_t  keyVal=0;;
  if(e_key_short_ok==key_type)
  {
    keyVal=SV_KEY_SHORT_PUSH|0x04;
  }
  else if(e_key_long_ok==key_type)
  {
    keyVal=SV_KEY_LONG_PUSH|0x04;
  }
  else if(e_key_long_repeat_ok==key_type)
  {
     keyVal=SV_KEY_LONG_PUSH|0x04|SV_KEY_REPEAT_PUSH;
  }
  else if(e_key_connect_short_ok==key_type)
  {
      keyVal=SV_KEY_CONNECT_SHORT_PUSH|0x04;
  }
  else if(e_key_short_up==key_type)
  {
    keyVal=SV_KEY_SHORT_PUSH|0x02;
  }
  else if(e_key_long_up==key_type)
  {
    keyVal=SV_KEY_LONG_PUSH|0x02;
  }
  else if(e_key_long_repeat_up==key_type)
  {
    keyVal=SV_KEY_LONG_PUSH|0x02|SV_KEY_REPEAT_PUSH;
  }
  else if(e_key_short_down==key_type)
  {
    keyVal=SV_KEY_SHORT_PUSH|0x01;
  }
  else if(e_key_long_down==key_type)
  {
    keyVal=SV_KEY_LONG_PUSH|0x01;
  }
  else if(e_key_long_repeat_dowm==key_type)
  {
    keyVal=SV_KEY_LONG_PUSH|0x01|SV_KEY_REPEAT_PUSH;
  }
  else if(e_key_short_mode==key_type)
  {
    keyVal=SV_KEY_SHORT_PUSH|0x08;
  }
  else if(e_key_connect_short_mode==key_type)
  {
      keyVal=SV_KEY_CONNECT_SHORT_PUSH|0x08;
  }
  else if(e_key_Long_mode==key_type)
  {
    keyVal=SV_KEY_LONG_PUSH|0x08;
  }
  else if(e_key_long_repeat_mode==key_type)
  {
      keyVal=SV_KEY_LONG_PUSH|0x08|SV_KEY_REPEAT_PUSH;
  }
  else
  {
    keyVal=0;
  }
  
  return keyVal;
}
e_key_type sv_key_get_key_type(void)
{
    key_stat = e_key_type_advile;	
    sv_bsp_key_process();
    return (key_stat);
}