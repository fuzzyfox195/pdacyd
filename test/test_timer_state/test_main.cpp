#include "timer_state.h"

#include <assert.h>

int main()
{
    TimerState state = TIMER_STATE_PAUSED;
    uint32_t elapsed_ms = 12000;
    uint32_t setted_ms = 30000;

    timer_reset_paused(&state, &elapsed_ms, &setted_ms);

    assert(state == TIMER_STATE_IDLE);
    assert(elapsed_ms == 0);
    assert(setted_ms == 0);
}
