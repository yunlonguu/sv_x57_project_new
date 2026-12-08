#define _SV_KEY_LIB_C_

#include <sv_key_lib.h>

#include "sv_os.h"


#define MAX_MSG_BUF		16
#define MAX_TOTAL_KEY		3
#define DEFAULT_LONG_PUSH	50
#define DEFAULT_SHORT_PUSH	5
#define DEFAULT_FREE_PUSH	20
#define DEFAULT_REPEAT_PUSH	2
#define DEFAULT_MINI_FILTER	2

#define SW_VERSION		12




void sv_key_init(sv_key_t *key,sv_key_cfg_t *Cfg)
{

 	key->uiDownTime=0;
	key->uiUpTime=0;
	key->uiDownTimeActual=0;
	
	Cfg->uiErrorTime=0xffff;	
	Cfg->uiShortPushTime=DEFAULT_SHORT_PUSH;
	Cfg->uiLongPushTime=DEFAULT_LONG_PUSH;
	Cfg->uiFreePushTime=DEFAULT_FREE_PUSH;
	Cfg->uiRepeatFreeTime=DEFAULT_REPEAT_PUSH;
	Cfg->uiRepeatTime=DEFAULT_REPEAT_PUSH;
	Cfg->uiMinFilterTime=DEFAULT_MINI_FILTER;

	
	Cfg->ShortPushEvent=(void *)0;
	Cfg->LongPushEvent=(void *)0;
	Cfg->FreePushEvent=(void *)0;
	Cfg->DownPushEvent=(void *)0;
	Cfg->UpEvent=(void *)0;
	Cfg->ErrorEvent=(void *)0;
	Cfg->RepeatPushEvent=(void *)0;
	Cfg->RepeatFreeEvent=(void *)0;	

}
void sv_set_Continuous_time(sv_key_t *key,sv_key_cfg_t *keyCfg)
{
  if(key->ContinuousStartTimeF>0)            ///<计时开始
  {
          if(key->ContinuousTime>=keyCfg->uiContinuousShortPushTime
             && key->ContinuousCnt == 1)
          {
              keyCfg->ShortPushEvent();
              key->ContinuousCnt = 0; 
              key->ContinuousTime = 0;
              key->ContinuousStartTimeF = 0;
              key->uiDownTime = 0;
              key->uiDownTimeActual=0; 
          }
          else
          {
              key->ContinuousTime++;     
          }
  }
}


/****************************************************************
ucState:   0:     no active key press  
         other:  active key press

ucIndex: 0-----n, Key number

*****************************************************************/
void sv_key_task(sv_key_t *key,sv_key_cfg_t *keyCfg,unsigned char ucKeyState)
{
        
	if(ucKeyState>0)  //active
	{
            key->uiUpTime=0;		
            if(key->uiDownTimeActual<0xffff)
            {
                key->uiDownTimeActual++;
            }

            if(key->uiDownTimeActual>(keyCfg->uiErrorTime+keyCfg->uiRepeatTime))
            {
                if(keyCfg->ErrorEvent!=(void *)0)
                {
                    keyCfg->ErrorEvent();
                }
                key->uiDownTimeActual=keyCfg->uiErrorTime;
            }

            if(key->uiDownTime<0xffff)
            {
                key->uiDownTime++;
                if(keyCfg->ContinuousKeyIsEnable>0)  ///<是否开启连按
                {
                    key->ContinuousStartTimeF=1;
                    key->ContinuousTime++;
                }
                if(key->uiDownTime==keyCfg->uiShortPushTime)
                {
                    if(keyCfg->DownPushEvent!=(void *)0)
                    {
                        keyCfg->DownPushEvent();
                    }
                }
                if(key->uiDownTime==keyCfg->uiLongPushTime)
                {
                    if(keyCfg->LongPushEvent!=((void *)0))
                    {
                        keyCfg->LongPushEvent(); 
                        key->ContinuousCnt = 0; 
                        key->ContinuousTime = 0;
                        key->ContinuousStartTimeF = 0;
                    }
                }
                else if(key->uiDownTime>(keyCfg->uiLongPushTime+keyCfg->uiRepeatTime))
                {	
                    if(keyCfg->RepeatPushEvent!=((void *)0))
                    {
                        keyCfg->RepeatPushEvent();
                    }
                    key->uiDownTime=keyCfg->uiLongPushTime;
                }
                else
                {

                }	
            }
	}
	else
	{
              if(keyCfg->ContinuousKeyIsEnable>0)
              {
                   if(key->uiDownTime>=keyCfg->uiMinFilterTime
                      && key->uiDownTime<=keyCfg->uiContinuousShortPushTime)
                   { 
                        key->ContinuousCnt++; 
                   }
                  if(key->ContinuousCnt >= keyCfg->ContinuousCnt)
                  {
                            keyCfg->ContinuousShortPushEvent();
                            key->ContinuousCnt = 0;             ///<清除连续短按标志
                            key->ContinuousTime = 0;
                            key->ContinuousStartTimeF = 0;      ///<清除
                            key->uiDownTime = 0;
                            key->uiDownTimeActual=0;
                  }
                  else
                  {

                  }
              }
              else
              {
                   ///<无连击
                   if(key->uiDownTime>=keyCfg->uiMinFilterTime
                      && key->uiDownTime<=keyCfg->uiShortPushTime
                      && keyCfg->ShortPushEvent!=((void *)0))
                   { 
                            keyCfg->ShortPushEvent();
                            key->ContinuousCnt = 0;///<清除连续短按标志
                            key->ContinuousTime = 0;
                   } 

              }	
              key->uiDownTime=0;
              key->uiDownTimeActual=0;
		if(key->uiUpTime<0xffff)
		{
			key->uiUpTime++;

                        if(key->uiUpTime==keyCfg->uiFreePushTime)
			{
				if(keyCfg->FreePushEvent!=((void *)0))
				{
                                    keyCfg->FreePushEvent();
				}
			}
			else
			{
			
			}
            
			if(key->uiUpTime==keyCfg->uiMinFilterTime)
			{
				if(keyCfg->UpEvent!=((void *)0))
				{
				keyCfg->UpEvent();
				}
			}	
		}	
                  ///<判断连按是否成立
                  sv_set_Continuous_time(key,keyCfg);
	}
}


