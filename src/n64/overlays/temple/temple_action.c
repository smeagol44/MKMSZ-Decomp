#include "action_calls.h"
#include "scene_trigger.h"
extern void temple_rearm_trigger_13(void), temple_802EDFBC(void), temple_blend_trigger_action_vertices(void);
extern void pickup_presentation_spawn(void), input_count_rapid_jumps(void), fighter_show_landing(void);
extern void player_directional_jump(u16, u16, u32, u32), player_set_horizontal_velocity(byte *, u32);
extern int player_read_jump_direction(void);
extern void effect_create_actor(int, byte *, int, int, int, int), player_directional_jump_tick(void);
extern byte input_map_empty[], field_800B1318[];
extern Trigger *scene_trigger;
extern byte *scene_floors;
extern signed char field_801AE581, field_801AE589;
extern short field_801AE728;
extern u16 g_stage_selector;

/* Direct .active stores for this pair cost one fewer instruction with GCC.
 * Keep the stock loading and scheduling via byte offsets. */
#define TRIGGER_ACTIVE_OFFSET(index) ((index) * sizeof(Trigger) + 0x14)

/* Installed as the saved player action at Temple 802EE074–802EE080.
 * Stream termination here tests a complete word, including its low bytes. */
void temple_run_trigger_13_action(void)
{
    byte *floor_table;
    Actor *player;
    int sound;
    u16 side;
    int i;

    actor_set_input_map(g_current_controller->actor, (int)input_map_empty);
    special_lock = 1;
    field_801AE581 = 1;
    g_current_controller->action = 0x304;
    sound = random_permille(500) != 0x8000 ? 0x37 : 0x36;
    gameplay_sfx_wrapper(sound, 0, sfx_pan_from_view());
    g_current_controller->action = 0x30D;
    g_player_controller->airborne_ticks = 0;
    player_actor->y = (u32)scene_trigger[13].y << 8;
    i = 0;
    player_actor->x = (u32)scene_trigger[13].x << 8;
    player_actor->velocity_y = 0;
    player_actor->acceleration_y = 0;
    player_actor->previous_y = (int)player_actor->y;
    player_actor->previous_x = (int)player_actor->x;
    g_current_controller->floor_y = player_actor->y;
    g_current_controller->action = 0x30D;
    g_current_controller->airborne_ticks = 0;
    scene_trigger[13].active = 0;
    animation_select_stream(1U, 7);
    animation_rate_init(3U);
    do {
        i += 1;
        animation_rate_advance();
        controller_wait(2);
    } while (i < 0xA);
    if (*(u32 *)g_current_controller->stream != 0) {
        do {
            animation_rate_advance();
            if (player_read_jump_direction() == 2) {
                special_lock = 0;
                g_current_controller->action = 0x303;
                controller_clone_alloc(0x15, temple_rearm_trigger_13);
                controller_clone_alloc(0x15, temple_802EDFBC);
                gameplay_sfx_wrapper(0x2C, 0, sfx_pan_from_view());
                input_count_rapid_jumps();
                player_directional_jump(0x1A, 0x1B, 0xFFFC6667, 0xFFF9B334);
            }
            if (*g_player_controller->input & 0x2000) {
                floor_table = scene_floors;
                *(int *)((byte *)scene_trigger + TRIGGER_ACTIVE_OFFSET(22)) = 0;
                *(int *)((byte *)scene_trigger + TRIGGER_ACTIVE_OFFSET(27)) = 0;
                field_801AE589 = 1;
                *(int *)(floor_table + 0x67C) += 0x37;
                gameplay_sfx_wrapper(0x2C, 0, sfx_pan_from_view());
                player = player_actor;
                side = (player->render & 0x10) ? 27 : 26;
                g_player_controller->action = 0x308;
                player_actor->flags &= ~0x10;
                controller_clone_alloc(0x15, temple_blend_trigger_action_vertices);
                g_player_controller->args[4] = (u32) &player_directional_jump_tick;
                g_player_controller->args[7] = 5;
                player_set_horizontal_velocity((byte *) player_actor, 0x19333U);
                actor_run_airborne_motion(player_actor, 0xD, 0xFFF4B852, 0x7851, 2, side);
                gameplay_sfx_wrapper(0x233, 0, sfx_pan_from_view());
                gameplay_sfx_wrapper(0x2C, 0, sfx_pan_from_view());
                player_set_horizontal_velocity((byte *) player_actor, 0x39999U);
                actor_run_airborne_motion(player_actor, 0xD, 0xFFF4B852, 0x7851, 2, -1);
                player_actor->flags |= 0x10;
                gameplay_sfx_wrapper(0x35, 0, sfx_pan_from_view());
                fighter_show_landing();
                g_current_controller->actor = 0;
                effect_create_actor(5, field_800B1318, player_actor->x - 0x1E00, player_actor->y, 0, 0x10);
                g_current_controller->actor = 0;
                effect_create_actor(5, field_800B1318, player_actor->x + 0x1E00, player_actor->y, 0, 0x10);
                special_lock = 0;
                g_stage_selector = 2;
                g_current_controller->actor = player_actor;
                scene_trigger[19].active = 0;
                controller_clone_alloc(0x15, pickup_presentation_spawn);
                field_801AE728 = 0;
                action_exit(player_actor);
            }
            controller_wait(1);
        } while (*(u32 *)g_current_controller->stream != 0);
    }
}
