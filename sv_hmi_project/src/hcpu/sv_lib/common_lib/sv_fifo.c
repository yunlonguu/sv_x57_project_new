#define _SV_FIFO_C_
#include "sv_fifo_cfg.h"
#include "sv_fifo.h"

void sv_fifo_init(sv_fifo_byte_t *fifo)
{

    fifo->uiPushIndex=0;
    fifo->uiPopIndex=FIFO_BYTE_DEPTH_MAX-1;
    fifo->uiDepth=0;
    fifo->uiDepthMax=0;
}





efifo_push_state_t sv_fifo_push_byte(sv_fifo_byte_t *fifo,unsigned char data)
{
	efifo_push_state_t RtnCode=efifo_push_fail;
	
       if (fifo->uiDepth < FIFO_BYTE_DEPTH_MAX)
       {
            if (fifo->uiPushIndex >=FIFO_BYTE_DEPTH_MAX)
            {
            fifo->uiPushIndex=0;
            }
        fifo->ucBuf[fifo->uiPushIndex]=data;
        fifo->uiPushIndex++;
        fifo->uiDepth++;
        if(fifo->uiDepthMax<fifo->uiDepth)
        {
            fifo->uiDepthMax=fifo->uiDepth;
        }
        RtnCode=efifo_push_ok;
       }
    return(RtnCode);

}

efifo_pop_state_t sv_fifo_pop_byte(sv_fifo_byte_t *fifo,unsigned char *data)
{
   efifo_pop_state_t ReturnData=efifo_pop_fail;
    unsigned int ui;

   if(fifo->uiDepth>0)
   {
        ui=fifo->uiPopIndex+1;
        if(ui>=(FIFO_BYTE_DEPTH_MAX))
        {
                 ui=0;
        }
        *data=fifo->ucBuf[ui];
        fifo->uiDepth--;
        fifo->uiPopIndex=ui;
         ReturnData=efifo_pop_ok;
    }

   return(ReturnData);
}

/***************************************************
 return remain free depth
****************************************************/
unsigned int sv_fifo_Get_freeLength(sv_fifo_byte_t *fifo)
{

	return((unsigned int)(FIFO_BYTE_DEPTH_MAX)-fifo->uiDepth);
}



/***************************************************
 return remain free depth
****************************************************/
unsigned int sv_fifo_Get_depth(sv_fifo_byte_t *fifo)
{

	return(fifo->uiDepth);
}


void sv_fifo_word_init(sv_fifo_word_t *fifo)
{

    fifo->uiPushIndex=0;
    fifo->uiPopIndex=FIFO_BYTE_DEPTH_MAX-1;
    fifo->uiDepth=0;
    fifo->uiDepthMax=0;
}

efifo_push_state_t sv_fifo_push_word(sv_fifo_word_t *fifo,unsigned int data)
{
	efifo_push_state_t RtnCode=efifo_push_fail;
	
       if (fifo->uiDepth < FIFO_BYTE_DEPTH_MAX)
       {
            if (fifo->uiPushIndex >=FIFO_BYTE_DEPTH_MAX)
            {
            fifo->uiPushIndex=0;
            }
        fifo->uiBuf[fifo->uiPushIndex]=data;
        fifo->uiPushIndex++;
        fifo->uiDepth++;
        if(fifo->uiDepthMax<fifo->uiDepth)
        {
            fifo->uiDepthMax=fifo->uiDepth;
        }
        RtnCode=efifo_push_ok;
       }
    return(RtnCode);

}


efifo_pop_state_t sv_fifo_pop_word(sv_fifo_word_t *fifo,unsigned int *data)
{
    efifo_pop_state_t ReturnData=efifo_pop_fail;
    unsigned int ui;

   if(fifo->uiDepth>0)
   {
        ui=fifo->uiPopIndex+1;
        if(ui>=(FIFO_BYTE_DEPTH_MAX))
        {
                 ui=0;
        }
        *data=fifo->uiBuf[ui];
        fifo->uiDepth--;
        fifo->uiPopIndex=ui;
        ReturnData=efifo_pop_ok;
    }

   return(ReturnData);
}

/***************************************************
 return remain free depth
****************************************************/
unsigned int sv_fifo_word_Get_freeLength(sv_fifo_word_t *fifo)
{

	return((unsigned int)(FIFO_BYTE_DEPTH_MAX)-fifo->uiDepth);
}


/***************************************************
 return remain free depth
****************************************************/
unsigned int sv_fifo_word_Get_depth(sv_fifo_word_t *fifo)
{

	return(fifo->uiDepth);
}



void sv_fifo_dword_init(sv_fifo_dword_t *fifo)
{

    fifo->uiPushIndex=0;
    fifo->uiPopIndex=FIFO_DWORD_DEPTH_MAX-1;
    fifo->uiDepth=0;
    fifo->uiDepthMax=0;
}

efifo_push_state_t sv_fifo_push_dword(sv_fifo_dword_t *fifo,unsigned long int data)
{
	efifo_push_state_t RtnCode=efifo_push_fail;
	
       if (fifo->uiDepth < FIFO_DWORD_DEPTH_MAX)
       {
            if (fifo->uiPushIndex >=FIFO_DWORD_DEPTH_MAX)
            {
            fifo->uiPushIndex=0;
            }
        fifo->uiBuf[fifo->uiPushIndex]=data;
        fifo->uiPushIndex++;
        fifo->uiDepth++;
        if(fifo->uiDepthMax<fifo->uiDepth)
        {
            fifo->uiDepthMax=fifo->uiDepth;
        }
        RtnCode=efifo_push_ok;
       }
    return(RtnCode);

}


efifo_pop_state_t sv_fifo_pop_dword(sv_fifo_dword_t *fifo,unsigned long int *data)
{
    efifo_pop_state_t ReturnData=efifo_pop_fail;
    unsigned int ui;

   if(fifo->uiDepth>0)
   {
        ui=fifo->uiPopIndex+1;
        if(ui>=(FIFO_DWORD_DEPTH_MAX))
        {
                 ui=0;
        }
        *data=fifo->uiBuf[ui];
        fifo->uiDepth--;
        fifo->uiPopIndex=ui;
        ReturnData=efifo_pop_ok;
    }

   return(ReturnData);
}

/***************************************************
 return remain free depth
****************************************************/
unsigned int sv_fifo_dword_Get_freeLength(sv_fifo_dword_t *fifo)
{

	return((unsigned int)(FIFO_DWORD_DEPTH_MAX)-fifo->uiDepth);
}


/***************************************************
 return remain free depth
****************************************************/
unsigned int sv_fifo_dword_Get_depth(sv_fifo_dword_t *fifo)
{

	return(fifo->uiDepth);
}


