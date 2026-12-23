/* What a fighter does once defeated. */
#include "action_calls.h"
#include "restart.h"
#include "paired_animation.h"
#include "experience.h"
#include "actors.h"

extern Controller *boss_controller;
extern int stage_id;
extern void overlay_target_802F2DA8(void);
extern void fire_god_run_defeat(void);
extern void water_god_defeat_sequence(void);
extern void quan_chi_defeat_standing(void);
extern void fighter_dissolve_after_defeat(void);
extern void fighter_dissolve_by_kind(void);
extern void fighter_get_up(int);
extern void reaction_preamble(int, int, int, int);
extern void animation_play_primary(u16, short);
extern void fighter_play_landing_sound(void);
extern void animation_repeat_get_up_phase(u16, u16);
extern void fighter_run_defeat(void);
extern void monk_drop_weapon(Actor *);
extern void grunt_drop_weapon(Actor *);
extern int player_experience;
extern int field_8009F7C0[];
extern int palette_acquire(byte *, short, short);
extern void wess_stop_tag(int);
extern void wess_play_tagged_event_with_params(int, int, int);
extern int field_800B1538[];
extern byte music_track_params[];
typedef struct {
    u16 count;
    byte pad2[6];
} CounterView;
extern CounterView field_801AE724[];
extern Controller *controller_clone_alloc(int type, Process entry);
extern void controller_wait(int ticks);
extern void actor_set_input_map(Actor *a, int value);
extern void actor_clear_motion(Actor *a);
extern int actor_top_fixed(Actor *a);
extern int actor_bottom_fixed(Actor *a);
extern void continue_panel_run(void);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char sfx_pan_from_view(void);
extern void debris_run_piece_f90(void);
extern void debris_run_piece_fbc(void);
extern void debris_run_piece_f98(void);
extern byte input_map_empty[];
extern int debris_floor_y;

void player_death_by_contact(void)
{
    int sum, half;
    g_current_controller->action = 0x502;
    g_current_controller->health = 0;
    g_current_controller->field69C = 0xDEADBEEF;
    actor_set_input_map(g_current_controller->actor, (int)input_map_empty);
    actor_clear_motion(g_current_controller->actor);
    gameplay_sfx_wrapper(0x1A, 0, sfx_pan_from_view());
    controller_wait(12);
    player_actor->flags = (player_actor->flags & ~0x10) | 0x20;
    sum = actor_top_fixed(player_actor) + actor_bottom_fixed(player_actor);
    half = sum >> 1;
    debris_floor_y = g_player_controller->floor_y;
    g_current_controller->arg0 = 0;
    g_current_controller->args[7] = half + (sum >> 2);
    g_current_controller->args[6] = player_actor->x - 0x1400;
    controller_clone_alloc(0x15, debris_run_piece_f90);
    g_current_controller->args[6] = player_actor->x + 0x1400;
    controller_clone_alloc(0x15, debris_run_piece_f90);
    g_current_controller->args[7] -= half;
    g_current_controller->args[6] = player_actor->x - 0x1400;
    controller_clone_alloc(0x15, debris_run_piece_f98);
    g_current_controller->args[6] = player_actor->x + 0x1400;
    controller_clone_alloc(0x15, debris_run_piece_f98);
    g_current_controller->args[6] = player_actor->x;
    g_current_controller->args[7] = actor_top_fixed(player_actor);
    controller_clone_alloc(0x15, debris_run_piece_fbc);
    controller_wait(60);
    continue_panel_run();
}

void fighter_mark_defeated(void)
{
    Actor *temp_s0;

    temp_s0 = g_current_controller->actor;
    reaction_preamble(2, 0, 0, 0);
    g_current_controller->action = 0x502;
    action_exit(temp_s0);
}

void fighter_dissolve_by_kind(void)
{
    Actor *a = g_current_controller->actor;
    u16 t = a->kind;
    if (t == 9 || t == 10 || (t == 20 || t == 13) || (t == 19 || t == 17) || t == 14) {
        controller_wait(60);
        a->palette = palette_acquire(a->base + field_800B1538[a->kind] + 4, 256, 0) - 128;
        animation_select_stream(0, 50);
        if (a->kind == 17) {
            wess_stop_tag(1);
            wess_play_tagged_event_with_params(0x235, 1, (int)music_track_params);
        }
        gameplay_sfx_wrapper(71, 0, sfx_pan_from_view());
        animation_play_phase(6);
        field_801AE724[a->spawn_slot].count--;
        actor_list_remove(a, &active_actors);
        controller_exit_current();
    }
    gameplay_sfx_wrapper(71, 0, sfx_pan_from_view());
    field_801AE724[a->spawn_slot].count--;
    actor_list_remove(a, &active_actors);
    controller_exit_current();
}

void fighter_check_defeat(void)
{
    Controller *c = g_current_controller;
    int reward;
    u16 kind;
    if (c == g_player_controller || c->health) return;
    kind = c->actor->kind;
    if ((kind != 18) & (kind != 28)) {
        if (c == boss_controller) boss_controller = 0;
        reward = field_8009F7C0[c->actor->kind];
        c->action = 0x502;
        player_experience += reward * 12 >> 8;
        if ((u32)(c->type - 2) < 2) saved_entries[saved_entry_count++] = c->saved_entry;
        {
            byte *stack = (byte *)g_current_controller + 0x620;
            g_current_controller->saved_entry = fighter_run_defeat;
            g_current_controller->sp = stack;
            g_current_controller->saved = stack;
            g_current_controller->entry = fighter_run_defeat;
            func_8007CB84(&g_current_controller->entry);
        }
    }
}

/* Resident code supplies an overlay address for selector 8. This is
 * a numeric target, without assuming which package is resident. */
void fighter_run_defeat(void)
{
    u32 raw;
    int kind;
    if (g_current_controller == boss_controller) boss_controller = 0;
    if (g_current_controller->actor->kind == 12) {
        RESUME_WITH_TARGET(fire_god_run_defeat);
    }
    if (g_current_controller->actor->kind == 11) {
        RESUME_WITH_TARGET(water_god_defeat_sequence);
    }
    if (g_current_controller->actor->kind == 8) {
        RESUME_WITH_TARGET(overlay_target_802F2DA8);
    }
    if (g_current_controller->actor->kind == 27) {
        RESUME_WITH_TARGET(quan_chi_defeat_standing);
    }
    raw = g_current_controller->actor->kind;
    kind = (u16)raw;
    if (((kind != 18) & (kind != 8)) && ((kind != 14) & (kind != 10)) &&
        ((kind != 9) & (kind != 13)) && ((kind != 28) & (kind != 19)) &&
        raw - 20 >= 2 && raw - 22 >= 2 && ((kind != 24) & (kind != 17)) &&
        ((stage_id != 7) & (stage_id != 9))) {
        fighter_dissolve_after_defeat();
    } else {
        fighter_dissolve_by_kind();
    }
    controller_wait(900);
    g_current_controller->action = 0x503;
    g_current_controller->health = 41;
    fighter_get_up(33);
}

void fighter_defeat_process(void)
{
    int reward;
    monk_drop_weapon(g_current_controller->actor);
    grunt_drop_weapon(g_current_controller->actor);
    reaction_preamble(0, (int)reaction_airborne_knockdown, 1, 0);
    if (g_current_controller->actor->kind == 11) {
        if (g_current_controller == boss_controller) boss_controller = 0;
        reward = field_8009F7C0[g_current_controller->actor->kind];
        g_current_controller->action = 0x502;
        player_experience += reward * 12 >> 8;
        RESUME_WITH_TARGET(fighter_run_defeat);
    }
    animation_play_primary(5, 30);
    if (g_current_controller == boss_controller) boss_controller = 0;
    reward = field_8009F7C0[g_current_controller->actor->kind];
    g_current_controller->action = 0x502;
    player_experience += reward * 12 >> 8;
    fighter_play_landing_sound();
    animation_repeat_get_up_phase(3, 1);
    RESUME_WITH_TARGET(fighter_run_defeat);
}
