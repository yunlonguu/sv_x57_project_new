#define _SV_EVENT_ACTION_C_
#include "sv_event_action_cfg.h"
#include "sv_event_action.h"


#define EVENT_ACTION_DISABLE	0
#define EVENT_ACTION_ENABLE		1

sv_event_action_t sv_event_action_arry[CFG_EVENT_ACTION_MAX];

unsigned char event_action_maxnum=0;

static sv_fifo_byte_t fifo_event;


void sv_event_action_init(void)
{
	unsigned char i=0;

	for(i=0;i<CFG_EVENT_ACTION_MAX;i++)
	{
		sv_event_action_arry[i].exec=(void *)0;
		sv_event_action_arry[i].isEnable=0;
		sv_event_action_arry[i].event=0;
	}

	event_action_maxnum=0;

	
	sv_fifo_init(&fifo_event);
}

unsigned char sv_event_action_add(unsigned char *name,sv_event_t event,void (*pAction)(void),unsigned char *index)
{
	unsigned char ucRtn=1;
	unsigned char i=0;


	for(i=0;i<CFG_EVENT_ACTION_MAX;i++)
	{
		if((sv_event_action_arry[i].isEnable==EVENT_ACTION_DISABLE)&&(sv_event_action_arry[i].exec==((void *)0)))
		{
			sv_event_action_arry[i].name=name;
			sv_event_action_arry[i].exec=pAction;
			sv_event_action_arry[i].event=event;
			sv_event_action_arry[i].isEnable=EVENT_ACTION_ENABLE;
			*index=i;
			ucRtn=0;
			event_action_maxnum++;
		  	break;
		}
	}
	
	return(ucRtn);
}


unsigned char sv_event_action_delete(unsigned char index)
{
	unsigned char ucRtn=1;
	
 	if((index<CFG_EVENT_ACTION_MAX)&&(sv_event_action_arry[index].exec!=((void *)0)))
  	{
		 sv_event_action_arry[index].name=(void *)0;
		  sv_event_action_arry[index].exec=((void *)0);
		  sv_event_action_arry[index].event=0;
		  sv_event_action_arry[index].isEnable=EVENT_ACTION_DISABLE;
		  ucRtn=0;

		  if(event_action_maxnum>0)
		  {
			event_action_maxnum--;
		  }
  	}

	return(ucRtn);
}




unsigned char sv_event_action_stop(unsigned char index)
{
	unsigned char ucRtn=1;
	
 	if(index<CFG_EVENT_ACTION_MAX)
  	{
		  sv_event_action_arry[index].isEnable=EVENT_ACTION_DISABLE;
		  ucRtn=0;
  	}

	return(ucRtn);
}


unsigned char sv_event_action_start(unsigned char index)
{
	unsigned char ucRtn=1;
	
 	if(index<CFG_EVENT_ACTION_MAX)
  	{
		if(sv_event_action_arry[index].exec!=((void *)0))
		{
		  sv_event_action_arry[index].isEnable=EVENT_ACTION_ENABLE;
		  ucRtn=0;
		}
  	}

	return(ucRtn);
}



unsigned char sv_event_action_modify(unsigned char index,unsigned char *name,sv_event_t event,void (*pAction)(void))
{
 	unsigned char ucRtn=1;
	
 	if((index<CFG_EVENT_ACTION_MAX)&&(pAction!=((void *)0)))
  	{
		if(sv_event_action_arry[index].isEnable==EVENT_ACTION_ENABLE)
		{
			sv_event_action_arry[index].name=name;
		  sv_event_action_arry[index].exec=pAction;
		  sv_event_action_arry[index].event=event;
		  ucRtn=0;
		}
  	}

	return(ucRtn);	
}




void sv_event_action_run_event(sv_event_t event)
{
	unsigned char i=0;

	for(i=0;i<CFG_EVENT_ACTION_MAX;i++)
	{
		if(sv_event_action_arry[i].event==event)
		{
			if((sv_event_action_arry[i].exec!=((void *)0))&&(sv_event_action_arry[i].isEnable!=EVENT_ACTION_DISABLE))
			{
				sv_event_action_arry[i].exec();
			}
		}
	}	
}


void sv_event_action_run_action(unsigned char index)
{

	if((sv_event_action_arry[index].exec!=((void *)0))&&(sv_event_action_arry[index].isEnable!=EVENT_ACTION_DISABLE))
	{
		sv_event_action_arry[index].exec();
	}

}



unsigned char sv_event_action_getMaxNum(void)
{

 	return((unsigned char)event_action_maxnum);
}

efifo_push_state_t sv_event_post(sv_event_t event)
{
	efifo_push_state_t state;
	state = sv_fifo_push_byte(&fifo_event, (unsigned char)event);
	return(state);
}


void sv_event_action_run(void)
{
	unsigned char data;
	if(sv_fifo_pop_byte(&fifo_event,&data)==efifo_pop_ok)
	{
		sv_event_action_run_event((sv_event_t)data);
	}

}




