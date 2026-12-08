#ifndef _SV_FIFO_H_
#define _SV_FIFO_H_


#include "sv_fifo_cfg.h"


#ifdef _SV_FIFO_C_
    #define EXTERN_SV_FIFO 
#else
    #define EXTERN_SV_FIFO  extern 
#endif 

typedef enum
{
	efifo_pop_ok=0,
	efifo_pop_fail=1,	

}efifo_pop_state_t;

typedef enum
{
	efifo_push_ok=0,
	efifo_push_fail=1,	

}efifo_push_state_t;


typedef struct
{
  
    unsigned char ucBuf[FIFO_BYTE_DEPTH_MAX];
    unsigned int uiPushIndex;
    unsigned int uiPopIndex;
    unsigned int uiDepth;       
    unsigned int uiDepthMax;

}sv_fifo_byte_t;


typedef struct
{
  
    unsigned int uiBuf[FIFO_WORD_DEPTH_MAX];
    unsigned int uiPushIndex;
    unsigned int uiPopIndex;
    unsigned int uiDepth;       
    unsigned int uiDepthMax;

}sv_fifo_word_t;

typedef struct
{
  
    unsigned long int uiBuf[FIFO_DWORD_DEPTH_MAX];
	//unsigned char 	  ucBuf[FIFO_DWORD_DEPTH_MAX];
    unsigned int uiPushIndex;
    unsigned int uiPopIndex;
    unsigned int uiDepth;       
    unsigned int uiDepthMax;

}sv_fifo_dword_t;

EXTERN_SV_FIFO void sv_fifo_init(sv_fifo_byte_t *fifo);
EXTERN_SV_FIFO efifo_pop_state_t sv_fifo_pop_byte(sv_fifo_byte_t *fifo,unsigned char *data);
EXTERN_SV_FIFO efifo_push_state_t sv_fifo_push_byte(sv_fifo_byte_t *fifo,unsigned char data);
EXTERN_SV_FIFO unsigned int sv_fifo_Get_depth(sv_fifo_byte_t *fifo);
EXTERN_SV_FIFO unsigned int sv_fifo_Get_freeLength(sv_fifo_byte_t *fifo);


EXTERN_SV_FIFO void sv_fifo_word_init(sv_fifo_word_t * fifo);
EXTERN_SV_FIFO efifo_pop_state_t sv_fifo_pop_word(sv_fifo_word_t *fifo,unsigned int *data);
EXTERN_SV_FIFO efifo_push_state_t sv_fifo_push_word(sv_fifo_word_t *fifo,unsigned int data);
EXTERN_SV_FIFO unsigned int sv_fifo_word_Get_depth(sv_fifo_word_t *fifo);
EXTERN_SV_FIFO unsigned int sv_fifo_word_Get_freeLength(sv_fifo_word_t *fifo);

EXTERN_SV_FIFO void sv_fifo_dword_init(sv_fifo_dword_t *fifo);
EXTERN_SV_FIFO efifo_push_state_t sv_fifo_push_dword(sv_fifo_dword_t *fifo,unsigned long int data);
EXTERN_SV_FIFO efifo_pop_state_t sv_fifo_pop_dword(sv_fifo_dword_t *fifo,unsigned long int *data);
EXTERN_SV_FIFO unsigned int sv_fifo_dword_Get_freeLength(sv_fifo_dword_t *fifo);
EXTERN_SV_FIFO unsigned int sv_fifo_dword_Get_depth(sv_fifo_dword_t *fifo);


#endif