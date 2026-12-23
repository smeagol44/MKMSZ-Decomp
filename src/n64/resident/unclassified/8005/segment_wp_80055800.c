#include "action_calls.h"
extern void actor_prioritize_current_draw(void);
extern void actor_apply_frozen_palette(void);
extern void reaction_reset_victim(void);
extern void sfx_stop_descriptor(int slot);
extern void reaction_thaw(void);
extern void shinnok_amulet(void);

void reaction_freeze(void)
{
    Actor *actor;
    Controller *controller;
    short i, j;
    int previous;

    actor = g_current_controller->actor;
    if (actor->kind == 0x1B) {
        sfx_stop_descriptor(0x1C9);
    }
    g_current_controller->incoming_action = 0x1A;
    reaction_reset_victim();
    g_current_controller->combo_hits -= 1;
    actor_apply_frozen_palette();
    controller = g_current_controller;
    if ((controller->action == 0x610) && (controller->actor->kind != 0x1D)) {
        previous = controller->freeze_count;
        controller->freeze_count = previous + 1;
        if (previous >= 9) {
            controller->freeze_count = 8;
        }
        g_current_controller->actor->channels[2][0] += 16;
        g_current_controller->actor->channels[0][0] += 16;
        g_current_controller->actor->channels[1][0] += 16;
        g_current_controller->actor->channels[2][1] += 16;
        g_current_controller->actor->channels[0][1] += 16;
        g_current_controller->actor->channels[1][1] += 16;
        g_current_controller->actor->channels[2][2] += 16;
        g_current_controller->actor->channels[0][2] += 16;
        g_current_controller->actor->channels[1][2] += 16;
        g_current_controller->actor->channels[2][3] += 16;
        g_current_controller->actor->channels[0][3] += 16;
        g_current_controller->actor->channels[1][3] += 16;
        for (i = 0; i < g_current_controller->freeze_count * 16; i++) {
            controller_wait(48);
            for (j = 0; j < 4; j++) {
                g_current_controller->actor->channels[2][j]--;
                g_current_controller->actor->channels[0][j]--;
                g_current_controller->actor->channels[1][j]--;
            }
        }
        reaction_thaw();
    }
    actor_clear_motion(actor);
    actor->flags |= 4;
    actor_prioritize_current_draw();
    g_current_controller->action = 0x610;
    g_current_controller->freeze_count = 0;
    actor->flags &= ~8;
    if (actor->kind == 0x1D) {
        shinnok_amulet();
    } else {
        controller_wait(0x100);
    }
    reaction_thaw();
}
