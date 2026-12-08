#ifndef _SV_EVENT_ACTION_H_
#define _SV_EVENT_ACTION_H_

#ifndef _SV_EVENT_ACTION_C_
#define EXTERN_EVENT_ACTION extern
#else
#define EXTERN_EVENT_ACTION
#endif

#include "sv_fifo.h"

typedef enum {

  sv_event_ignon            = 0,
  sv_event_ignoff           = 1,
  sv_event_wakeup           = 2,
  sv_event_goto_sleep       = 3,
  sv_event_sleep            = 4,
  sv_event_goto_wakeup      = 5,
  sv_event_max              = 6,
  sv_event_lcd_data_updated = 7,
} sv_event_t;

typedef struct {
  unsigned char *name;
  unsigned char isEnable;
  sv_event_t event;
  void (*exec)(void);
} sv_event_action_t;

EXTERN_EVENT_ACTION void sv_event_action_init(void);
EXTERN_EVENT_ACTION unsigned char sv_event_action_delete(unsigned char index);
EXTERN_EVENT_ACTION unsigned char sv_event_action_stop(unsigned char index);
EXTERN_EVENT_ACTION unsigned char sv_event_action_start(unsigned char index);
EXTERN_EVENT_ACTION void sv_event_action_run_event(sv_event_t event);
EXTERN_EVENT_ACTION void sv_event_action_run_action(unsigned char index);
EXTERN_EVENT_ACTION unsigned char sv_event_action_getMaxNum(void);
EXTERN_EVENT_ACTION unsigned char sv_event_action_modify(unsigned char index,
                                                         unsigned char *name,
                                                         sv_event_t event,
                                                         void (*pAction)(void));
EXTERN_EVENT_ACTION unsigned char sv_event_action_add(unsigned char *name,
                                                      sv_event_t event,
                                                      void (*pAction)(void),
                                                      unsigned char *index);

EXTERN_EVENT_ACTION efifo_push_state_t sv_event_post(sv_event_t event);

EXTERN_EVENT_ACTION void sv_event_action_run(void);
#endif