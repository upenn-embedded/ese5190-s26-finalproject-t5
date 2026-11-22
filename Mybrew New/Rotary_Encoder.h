#ifndef MYBREW_ROTARY_ENCODER_H
#define MYBREW_ROTARY_ENCODER_H
#include <stdint.h>

typedef enum {
    ROTARY_EVENT_NONE = 0,
    ROTARY_EVENT_CW,
    ROTARY_EVENT_CCW,
    ROTARY_EVENT_PRESS
} rotary_event_t;

void rotary_encoder_init(void);
rotary_event_t rotary_encoder_poll(void);
#endif
