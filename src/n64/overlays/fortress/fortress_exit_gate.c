#include "action_calls.h"
#include "target_access.h"
#include "trigger_switch.h"
#include "stage_sound.h"

extern byte *pickup_resources;
extern Actor *encounter_actor; /* the boss, see fortress_boss.c */
extern short view_limits_locked;
extern short field_802F177A; /* 0 while open, 1 once reached, 2 when gone */
extern int gameplay_hold;
extern void effect_create_actor(int, byte *, int, int, int, int);
extern signed char sfx_pan_at_fixed_x(int);
extern void sfx_play_panned(int, int, int), wess_stop_tag(int);
extern void texture_release(int), palette_release(short);

typedef struct { u16 high, low; } Scale;

#define SELF g_current_controller
#define OWN TARGET_RECORD(Actor, SELF->actor)

void fortress_run_exit_gate(void)
{
    StageSound sound;
    Scale *scale;
    int start;
    int x, limit;
    int count;

    if (encounter_actor->render & 0x10) {
        x = -0x55730;
        limit = -0x50500;
    } else {
        x = 0x55730;
        limit = 0x50F00;
    }
    trigger_window.x = trigger_window.min_x = trigger_window.max_x = limit;
    SELF->actor = 0;
    effect_create_actor(1, pickup_resources + 0x15880, x, 0xFFFF0CA8, 0, 0);
    OWN->render &= ~0x1000;
    controller_remove(OWN->owner);
    start = (int)SELF->stream;
    scale = (Scale *)&OWN->scale;
    scale->high = scale->low = 448;
    if (!(encounter_actor->render & 0x10))
        OWN->render |= 0x10;
    animation_rate_init(1);
    count = 0;
    field_802F177A = 0;
    sound.params.kind = 0;
    sfx_play_tagged(490, 18, sfx_pan_at_fixed_x(OWN->x), &sound.params);
    for (;;) {
        /* Louder as the window nears the gate. */
        if (x < 0) {
            if (trigger_window.x <= -250000)
                sound.params.field4 = 127;
            else if (trigger_window.x > 0)
                sound.params.field4 = 0;
            else
                sound.params.field4 = 127 - (trigger_window.x + 250000) / 1969;
        } else {
            if (trigger_window.x >= 250000)
                sound.params.field4 = 127;
            else if (trigger_window.x < 0)
                sound.params.field4 = 0;
            else
                sound.params.field4 = (trigger_window.x - 250000) / 1969 + 127;
        }
        sound.params.field5 = sfx_pan_from_view();
        wess_queue_tag_update(18, &sound);
        if ((x < 0 && player_actor->x < x) || (x > 0 && player_actor->x > x)) {
            if (g_player_controller->health)
                break;
        }
        animation_rate_advance();
        if ((short)count == 10) {
            view_limits_locked = 0;
            trigger_window.x_mode = 0;
            trigger_window.fade = 0;
            gameplay_hold = 0;
        }
        count++;
        controller_wait(2);
    }
    field_802F177A = 1;
    gameplay_hold = 1;
    player_actor->flags |= 0x20;
    wess_stop_tag(18);
    sfx_play_panned(559, 0, sfx_pan_from_view());
    /* Play the stream backwards to its start. */
    SELF->stream -= 8;
    while ((int)SELF->stream > start) {
        animation_advance((byte *)SELF->actor);
        SELF->stream -= 8;
        controller_wait(2);
    }
    field_802F177A = 2;
    actor_list_remove(SELF->actor, &active_actors);
    texture_release((short)OWN->texture_copy);
    palette_release(OWN->palette + 128);
    controller_exit_current();
}
