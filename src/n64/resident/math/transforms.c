/* Tests and blends on transformed points. */
#include "matrix_ops.h"
#include "contact_bounds.h"
#include "action_calls.h"
#include "trigger_switch.h"

extern int angle_sine_q12_alt(int);
extern int view_divisor;
extern int view_divisor_default;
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

int contact_hull_contains_xy(int *pos, ContactHull *hull)
{
    int delta[3];
    short direction[4];
    int face;

    /* GCC 2.7.2, N64 only. Each face imports existing stack bytes.
     * The normalizer writes nothing on zero XY. The first test can read
     * caller SP-0x20 from face construction or a previous point test.
     * Later faces inherit the last direction in the same frame.
     * See docs/campaigns/omega/13/omega13-collision.md before changing either frame. */
    for (face = 0; face < 6; face++) {
        __asm__("" : "=m"(direction));
        delta[0] = pos[0] - hull->point[face][0];
        delta[1] = pos[1] - hull->point[face][1];
        delta[2] = 0;
        vector_normalize_q12_short(delta, direction);
        if (direction[0] * hull->normal[face][0] + direction[1] * hull->normal[face][1] > 0)
            return 0;
    }
    return 1;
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
