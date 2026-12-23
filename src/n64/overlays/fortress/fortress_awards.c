#include "action_calls.h"

extern short field_800C11F8, field_801AE45C, field_801AE4C0, g_stage_selector;
extern int field_8011200C, field_802E72C8;
extern u32 lives, stage_awards;
extern byte field_800B1BD0[];
extern void continue_panel_run(void), stage_reload_with_fade(void);
extern void func_8005EF5C(int, byte *, int, int, int, int);
extern void pickup_presentation_spawn(void);

/* At the loop head state is always the masked 0..7 word. Stock compares
 * that complete register to the unmasked arithmetic shift in v0. */
static inline int prior_awards(short state)
{
    register int previous __asm__("$3");
    __asm__("" : "=r"(previous) : "0"(state));
    return previous;
}

void fortress_process_award_changes(void)
{
    short state = ((int)stage_awards >> 3) & 7;
    short pending;
    short bit = 2;
    register int y __asm__("$19");
    register int x __asm__("$20");

    pending = 0;
    if (state)
        pending = state;

    for (;;) {
        if (pending || prior_awards(state) != (int)stage_awards >> 3) {
            if (pending) {
                state = pending & (1 << bit);
                if (--bit < 0)
                    pending = 0;
            } else {
                state ^= ((int)stage_awards >> 3) & 7;
                bit = -2;
            }
            switch (state) {
            case 1:
                if (bit == -2) {
                    g_stage_selector = 5;
                    controller_clone_alloc(0x15, pickup_presentation_spawn);
                }
                state = 0;
                x = 0xA8000;
                y = -0x160400;
                break;
            case 2:
                if (bit == -2) {
                    g_stage_selector = 6;
                    controller_clone_alloc(0x15, pickup_presentation_spawn);
                }
                state = 1;
                x = 0x3C0000;
                y = -0x160400;
                break;
            case 4:
                /* This case leaves both positions as carried by s4 and s3.
                 * On the first pass these may be the incoming saved words. */
                __asm__("" : "=r"(x), "=r"(y));
                g_current_controller->arg0 = 0;
                field_802E72C8 = 0;
                field_800C11F8 = 1;
                g_stage_selector = 8;
                field_801AE4C0 = g_player_controller->field654;
                if (field_8011200C < 0x13EC) {
                    field_801AE45C = 0;
                    lives = 0;
                    continue_panel_run();
                } else {
                    stage_reload_with_fade();
                }
                break;
            default:
                state = -1;
            }
            if (state != -1) {
                g_current_controller->actor = 0;
                func_8005EF5C(state, field_800B1BD0, x, y, 0, 0);
            }
            state = ((int)stage_awards >> 3) & 7;
        }
        controller_wait(4);
    }
}
