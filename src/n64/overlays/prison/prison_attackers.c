#include "action_calls.h"
#include "target_access.h"

extern byte *prison_attacker_file; /* file 8F */
extern int front_layer, stage_setup_count;
extern short saved_player_health;
extern short stage_reload_pending, g_stage_selector;
extern int palette_acquire(byte *, short, short), random_uniform(int);
extern void actor_sample_floor_y(Actor *), stage_reload_with_fade(void);
extern void sfx_play_random_sound(int, int, int, signed char), sfx_play_random_kind_sound(int, int, int, int, int);
extern void hit_blood_start(void);

#define SELF g_current_controller
#define FIGURE(i) TARGET_RECORD(Actor, pair.actor[i])
#define BANK ((u32 *)prison_attacker_file)

/* prison_capture.c starts this process and waits for its own arg0, which
 * the first blow here sets. Two figures close in on the held player, then
 * strike at separate random intervals until the stage reloads. */
void prison_run_capture_attackers(void)
{
    struct { Actor *actor[2]; byte *stream[2]; short timer[2]; } pair;
    byte *idle, *strike;
    Controller *parent;
    int palette, x;
    short i, reload, state;
    u32 *bank;
    u32 offset, colors;

    parent = (Controller *)SELF->arg0;
    colors = 0x1B7E0;
    colors += (u32)prison_attacker_file;
    palette = palette_acquire((byte *)colors, 0x100, 0);
    for (i = 0; i < 2; i++) {
        bank = BANK;
        pair.actor[i] = actor_from_selector(&bank[40], 0, (byte *)bank, 1);
        offset = bank[40];
        SELF->stream = prison_attacker_file + offset;
        FIGURE(i)->texture_copy = i ? 34 : 33;
        FIGURE(i)->palette = palette - 128;
        FIGURE(i)->render = i ? 0x1040 : 0x1050;
        FIGURE(i)->flags = 0x32;
        FIGURE(i)->x = i == 0 ? 0x44A1E8 : 0x412FE8;
        FIGURE(i)->y = 0xC000;
        FIGURE(i)->layer = front_layer;
        FIGURE(i)->body_height = 108;
        actor_sample_floor_y(pair.actor[i]);
        actor_list_insert(pair.actor[i], &active_actors);
        animation_advance((byte *)pair.actor[i]);
        pair.stream[i] = SELF->stream;
    }
    reload = 0;
    state = -1;
    for (;;) {
        if (reload > 0 && --reload == 0) {
            SELF->arg0 = 1;
            stage_setup_count = 0;
            stage_reload_pending = 1;
            g_stage_selector = 5;
            saved_player_health = g_player_controller->health;
            stage_reload_with_fade();
        }
        if ((FIGURE(0)->flags & 0x20) && !player_actor->velocity_x) {
            FIGURE(0)->flags &= ~0x20;
            FIGURE(1)->flags &= ~0x20;
            FIGURE(1)->velocity_x = 0x13880;
            FIGURE(0)->velocity_x = -0x13880;
        }
        if (FIGURE(0)->velocity_x && FIGURE(0)->x <= player_actor->x + 0x8D00) {
            FIGURE(0)->velocity_x = FIGURE(1)->velocity_x = 0;
            offset = (u32)prison_attacker_file;
            offset = *(u32 *)offset;
            pair.stream[0] = pair.stream[1] = idle = prison_attacker_file + offset;
            state = 0;
        }
        if (state >= 0) {
            if (state == 0) {
                offset = BANK[18];
                pair.stream[0] = strike = prison_attacker_file + offset;
                pair.timer[0] = 1;
                pair.timer[1] = random_uniform(10) * 2 + 1;
                state = -2;
                reload = 30;
            } else {
                state--;
            }
        }
        for (i = 0; i < 2; i++) {
            SELF->stream = pair.stream[i];
            if (state >= -1) {
                animation_advance((byte *)pair.actor[i]);
            } else if (pair.timer[i] > 2) {
                animation_advance((byte *)pair.actor[i]);
                pair.timer[i] -= 2;
                if (pair.timer[i] == 1)
                    SELF->stream = strike;
            } else if (pair.timer[i] == 1) {
                animation_advance((byte *)pair.actor[i]);
                if (*(int *)SELF->stream == 0) {
                    pair.timer[i] = 2;
                    SELF->stream += 4;
                    parent->arg0 = 1;
                    pair.stream[i] = SELF->stream;
                    SELF->stream = (byte *)(i == 0 ? 0x4000 : 0x8000);
                    x = FIGURE(i)->x;
                    SELF->args[6] = i == 0 ? x - 0x6400 : x + 0x6400;
                    SELF->args[7] = FIGURE(i)->y + 0xA000;
                    SELF->arg0 = player_actor->z;
                    TARGET_AT(Controller *, controller_clone_alloc(0x15, hit_blood_start), 0x6E0) = g_player_controller;
                    SELF->stream = pair.stream[i];
                    sfx_play_random_sound(3, 2, 0, sfx_pan_from_view());
                    sfx_play_random_kind_sound(6, 2, 0, sfx_pan_from_view(), g_player_controller->actor->kind);
                }
            } else {
                animation_advance((byte *)pair.actor[i]);
                if (*(int *)SELF->stream == 0) {
                    pair.timer[i] = random_uniform(10) * 2 + 1;
                    SELF->stream = idle;
                }
            }
            pair.stream[i] = SELF->stream;
        }
        controller_wait(4);
    }
}
