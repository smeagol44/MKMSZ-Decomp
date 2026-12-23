#include "action_calls.h"

extern short view_limits_locked, g_stage_selector;
#include "stage_storage.h"
extern int stage_id, view_scale;
extern int camera_ease_shift, camera_radius_shift;

/* Signed comparisons follow 32-bit subtraction, even on wrap. */
#define DIFFERENCE(a, b) ((int)((u32)(a) - (b)))
#define HALF_SPAN(a, b) ((DIFFERENCE(a, b) < 0 ? DIFFERENCE(b, a) : DIFFERENCE(a, b)) / 2)

/* Spawned by 8000B8A0 on the active fighter path. The lookup relies
 * on a live class 2 or 3 with an actor. The permanent pool slot stays
 * selected across waits, including when the other class becomes active.
 * +684 is an integer scale limit in this process, despite the shared
 * pointer view. Stock shifts at 8009B000 and 8009B004 are 4 and 5. */
void camera_track_opponent(void)
{
    register int *limits __asm__("$18");
    int first;
    register int slot __asm__("$16");
    int bound;
    register int early __asm__("$2");
    int scale, center, target, midpoint, half, radius;
    register int x __asm__("$6");
    int low = g_current_controller->field680;
    int high = (int)g_current_controller->field684;
    Controller *other;

    scale = low;
    for (slot = 0; slot < 2; slot++) {
        other = controller_find_masked(slot + 2, 0xFFFF);
        if (other) break;
    }
    trigger_window_min_x[2] = 1;
    view_limits_locked = 1;

    center = HALF_SPAN(g_player_controller->actor->x, other->actor->x);
    if (g_player_controller->actor->x < other->actor->x)
        center = (u32)center + g_player_controller->actor->x;
    else
        center = (u32)center + other->actor->x;

    /* The alternate shifts disappear on the first decrease in scale. */
    first = 1;
    do {
        half = HALF_SPAN(g_player_controller->actor->x, other->actor->x);
        target = half >> 7;
        if (target < low) target = low;
        if (target > high) target = high;
        if (target < scale) {
            target = scale - ((scale - target) >> 3);
            first = 0;
        } else if (target > scale) {
            early = first;
            if (early) target = scale + ((target - scale) >> camera_ease_shift);
            else target = scale + ((target - scale) >> 3);
        }

        if (g_player_controller->actor->x < other->actor->x)
            midpoint = (u32)half + g_player_controller->actor->x;
        else
            midpoint = (u32)half + other->actor->x;
        if (midpoint < center) {
            early = first;
            if (early) midpoint = (u32)center - (DIFFERENCE(center, midpoint) >> camera_ease_shift);
            else midpoint = (u32)center - (DIFFERENCE(center, midpoint) >> 3);
        } else if (center < midpoint) {
            early = first;
            if (early) midpoint = (u32)center + (DIFFERENCE(midpoint, center) >> camera_ease_shift);
            else midpoint = (u32)center + (DIFFERENCE(midpoint, center) >> 3);
        }
        /* Keep the actor load before the shift word on one arm and
         * its x coordinate live to the end of the other. */
        early = first;
        if (early) {
            register Actor *hero __asm__("$2") = g_player_controller->actor;
            __asm__ __volatile__("" ::: "memory");
            radius = (u32)target << camera_radius_shift;
            x = hero->x;
        } else {
            radius = (u32)target << 7;
            x = g_player_controller->actor->x;
            __asm__("" : : "r"(x));
        }
        bound = (u32)x - radius;
        if (midpoint < bound) midpoint = bound;
        else {
            bound = (u32)x + radius;
            if (midpoint > bound) midpoint = bound;
        }
        if (stage_id == 9 && g_stage_selector >= 8) {
            if (midpoint < -0x4C500) midpoint = -0x4C500;
            else if (midpoint > 0x4C500) midpoint = 0x4C500;
        }
        scale = target;
        center = midpoint;
        /* Preserve the base across the last wait for the +8 clear. */
        limits = trigger_window_min_x;
        __asm__("" : "=r"(limits) : "0"(limits));
        view_scale = scale;
        limits[0] = center;
        trigger_window_max_x = center;
        controller_wait(1);
    } while (other->health);
    view_scale = low;
    view_limits_locked = 0;
    limits[2] = 0;
    controller_exit_current();
}
