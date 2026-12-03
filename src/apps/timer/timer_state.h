#ifndef TIMER_STATE_H
#define TIMER_STATE_H

#include <stdint.h>

enum TimerState {
    TIMER_STATE_IDLE,
    TIMER_STATE_SETTED,
    TIMER_STATE_RUNNING,
    TIMER_STATE_PAUSED
};

static inline void timer_reset_paused(enum TimerState *state,
                                      uint32_t *elapsed_ms,
                                      uint32_t *setted_ms)
{
    *state = TIMER_STATE_IDLE;
    *elapsed_ms = 0;
    *setted_ms = 0;
}

#endif
