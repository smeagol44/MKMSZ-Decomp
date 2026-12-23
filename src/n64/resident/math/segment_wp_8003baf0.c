#include "action_calls.h"
#include "trigger_switch.h"

extern int angle_sine_q12_alt(int);
extern int view_divisor, view_divisor_default;

/* The independent transitions run in order every two ticks. Each saves
 * the current value at both the start and the beginning of the return. */
#define BLEND(view, start, target, angle, increment) { \
    angle += increment; \
    if (angle > 0x400) angle = 0x400; \
    fraction = angle_sine_q12_alt(angle) + 0x1000; \
    fraction >>= 1; \
    view = ((start * (0x1000 - fraction)) >> 12) + ((target * fraction) >> 12); \
}

#define UPDATE(view, on, dest, reset, duration, state, start, target, angle, increment) { \
    if (((on) != 0) & (state == 0)) { \
        angle = -0x400; \
        increment = 0x800 / duration; \
        state = 1; \
        start = view; \
        target = dest; \
    } else if (((on) != 0) & (state > 0)) { \
        target = dest; \
        BLEND(view, start, target, angle, increment); \
    } else if (state > 0) { \
        state = -1; \
        angle = -0x400; \
        increment = 0x800 / duration; \
        start = view; \
        target = reset; \
    } else if (state < 0) { \
        BLEND(view, start, target, angle, increment); \
        if (angle >= 0x400) state = 0; \
    } \
}

void view_blend_process(void)
{
    int stateA = 0, stateB = 0;
    int fraction;
    int startA, targetA, angleA, stepA;
    int startB, targetB, angleB, stepB;

    for (;;) {
        UPDATE(view_divisor, view_divisor_override, view_divisor_target, view_divisor_default, view_divisor_duration,
               stateA, startA, targetA, angleA, stepA);
        UPDATE(view_scale, view_scale_override, view_scale_target, view_scale_default, view_scale_duration,
               stateB, startB, targetB, angleB, stepB);
        controller_wait(2);
    }
}
