#include "action_calls.h"
#include "scene_trigger.h"
#include "stage_fall.h"

extern Trigger *scene_trigger;
extern void controller_swap(Controller *a, Controller *b);
extern byte input_map_empty[];
extern byte field_800B12DC[];
extern byte field_800B1318[];
extern byte scene_floor_active[];
extern void pad_schedule_pulses(short priority, short b, short c, short d, u16 e, u16 f, u16 g, u16 h);
extern int random_spread(int limit);
extern int animation_find_cursor_word(Controller *c, u16 flag, short index, short count);
extern void continue_panel_run(void);
extern void fall_clamp_player_to_trigger(void);
extern void camera_shake_unit_amplitude(void);
extern void effect_create_actor(int, byte *, int, int, int, int);
extern void sfx_play_panned(int slot, int arg, int value);
extern void wess_stop_tag(int);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern int stage_id;

void fall_clamp_player_to_trigger(void)
{
    /* The parent skips this child for the alternate mode (-1). */
    int i = g_current_controller->args[6];
    int width = scene_trigger[i].width;
    int left = (scene_trigger[i].x - (width >> 1)) << 8;
    int right = left + (width << 8);
    int correction;
    while (player_actor->acceleration_y) {
        correction = left - actor_left_fixed(player_actor);
        if (correction > 0) player_actor->x += correction;
        correction = right - actor_right_fixed(player_actor);
        if (correction < 0) player_actor->x += correction;
        controller_wait(2);
    }
    controller_exit_current();
}

void player_fall_transition(void)
{
    short start, frame;
    int dir, i;
    byte *effect;

    actor_set_input_map(g_current_controller->actor, (int)input_map_empty);
    special_lock = 1;
    sfx_play_panned(0xAA, 2, sfx_pan_from_view());
    player_actor->flags |= 0x4000;
    if (stage_id == 0)
        scene_floor_active[1] = 0;
    if (stage_id == 3)
        player_set_horizontal_velocity((byte *)player_actor, 0);
    /* args[6] holds the trigger index or alternate mode until effect setup
     * below, which reuses the slot for a controller address. */
    if (g_current_controller->args[6] != (u32)FALL_ALTERNATE_MODE)
        controller_clone_alloc(0x15, fall_clamp_player_to_trigger);

    if (g_current_controller->action == 0x308) {
        animation_select_stream(0, 0x2E);
        g_current_controller->stream += 8;
        animation_play_phase(2);
        animation_select_stream(0, 0x1E);
        g_current_controller->stream += 16;
        animation_advance((byte *)g_current_controller->actor);
        controller_wait(2);
    } else {
        start = animation_find_cursor_word(g_player_controller, 0, 0x1E, 5);
        if (start <= 0) {
            animation_select_stream(0, 0x1E);
            g_current_controller->stream += 4;
            start = 1;
        }
        for (frame = start; frame < 5; frame++) {
            animation_advance((byte *)g_current_controller->actor);
            controller_wait(2);
        }
    }

    g_current_controller->action = 0x50A;
    animation_select_stream(1, 8);
    animation_rate_init(2);
    do {
        animation_rate_advance();
        controller_wait(1);
    } while (player_actor->y < g_current_controller->floor_y && g_current_controller->airborne_ticks);
    player_actor->acceleration_y = 0;
    actor_clear_motion(player_actor);
    player_actor->y = g_current_controller->floor_y < 30000 ? g_current_controller->floor_y : player_actor->y;
    pad_schedule_pulses(10, 30, 30, 3, 0, 6, 5, 6);
    wess_stop_tag(2);
    sfx_play_panned(16, 0, sfx_pan_from_view());

    dir = player_actor->render & 0x10 ? 1 : -1;
    effect = g_current_controller->args[6] == (u32)FALL_ALTERNATE_MODE ? field_800B1318 : field_800B12DC;
    g_current_controller->actor = 0;
    effect_create_actor(3, effect, player_actor->x + dir * 0x4600 + ((u32)random_spread(15) << 8),
                  player_actor->y + ((u32)random_spread(15) << 8), 0, 0x30);
    g_current_controller->args[6] = (u32)g_current_controller->next;
    for (i = 0; i <= 0x7800; i += 0x3C00) {
        effect_create_actor(3, effect, player_actor->x - i * dir + ((u32)random_spread(15) << 8),
                      player_actor->y + ((u32)random_spread(15) << 8), 0, 0);
    }
    controller_swap((Controller *)g_current_controller->args[6], g_current_controller->next);

    g_current_controller->actor = (Actor *)1;
    g_current_controller->args[6] = 1;
    controller_clone_alloc(0x15, camera_shake_unit_amplitude);
    g_current_controller->actor = player_actor;
    animation_select_stream(0, 0x1E);
    g_current_controller->stream += 28;
    animation_advance((byte *)g_current_controller->actor);
    g_current_controller->action = 0x502;
    g_current_controller->health = 0;
    g_current_controller->airborne_ticks = 0;
    g_player_controller->request = 0;
    controller_wait(120);
    continue_panel_run();
    for (;;)
        controller_wait(1);
}
