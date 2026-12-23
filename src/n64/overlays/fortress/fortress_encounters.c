#include "resource_calls.h"
#include "action_calls.h"
#include "event_region.h"
#include "pickup.h"
#include "fortress_encounters.h"

extern u32 arena_bump_alloc(u32);
extern void arena_rewind(u32);
extern void controller_remove_masked(u16, u16);
extern short scripted_uppercut_state, loading_text_active;
extern int gameplay_hold;
extern Controller *boss_controller;
extern byte music_track_params[];
extern Actor *uppercut_prop_actor;
extern byte field_802C1B64;
extern short field_802E6E54;
extern byte *field_802E7DC4, *field_802E83E4;
extern void draw_load_wait_text(void);
extern int scene_advance_from_source(int, int), scene_reverse_from_source(int, int);
extern void remove_active_opponents(void);
extern void earth_boss_setup_stub_a(int, int);
extern void earth_boss_setup_stub_b(int);
extern void sfx_play_panned(int, int, int);
extern signed char sfx_pan_at_world_x(int);
extern void enemy_command_interpret(void);
extern void wess_stop_all(void);
extern void wess_play_tagged_event_with_params(int, int, int);
extern void wess_stop_tag(int);
extern short g_stage_selector;
extern void palette_release(short);
extern void pickup_action(void);
extern int raw_file_load(int, void *);
extern short enemy_command_signals;
extern byte scene_block_active[];
extern int field_802E7270;
extern Pickup fortress_records[];

#define ROOM field_802F15B8[i]
#define PLAYER_X (player_actor->x >> 8)
#define OTHER_X (other->actor->x >> 8)
#define ACTION g_player_controller->action
#define LIMIT (scene_objects[field_802F15AC[0]].frame_count - 1)
#define SOUND_ARG sfx_pan_at_world_x(scene_objects[ROOM.first].y)

void fortress_run_three_encounters(void)
{
    short i, frame;
    Controller *other;
    u32 *asset;

    while (field_802E6E54 != 7) {
        for (i = 0; i < 3; i++) {
            if ((field_802E6E54 >> i) & 1)
                continue;
            if ((player_actor->y >> 8) != ROOM.y)
                continue;
            /* Only the first two encounters test +6B2 on entry. */
            if (i < 2) {
                if (PLAYER_X > ROOM.x || PLAYER_X < ROOM.x - 1750 ||
                    g_player_controller->airborne_ticks)
                    continue;
                other = controller_find_masked(2, 0xFFFF);
                if (other && OTHER_X < ROOM.x + 393 && OTHER_X > ROOM.x - 1750)
                    continue;
                other = controller_find_masked(3, 0xFFFF);
                if (other && OTHER_X < ROOM.x + 393 && OTHER_X > ROOM.x - 1750)
                    continue;
            } else {
                if (PLAYER_X < ROOM.x || PLAYER_X > ROOM.x + 1750)
                    continue;
                other = controller_find_masked(2, 0xFFFF);
                if (other && OTHER_X > ROOM.x - 393 && OTHER_X < ROOM.x + 1750)
                    continue;
                other = controller_find_masked(3, 0xFFFF);
                if (other && OTHER_X > ROOM.x - 393 && OTHER_X < ROOM.x + 1750)
                    continue;
            }

            scene_block_active[ROOM.trigger] = 1;
            asset = ROOM.asset_slot;
            if (g_stage_selector != i + 2) {
                gameplay_hold = 1;
                while (((ACTION != 0x303) & (ACTION != 0x305)) &&
                       ((ACTION != 0x307) & (ACTION != 0x30E)))
                    controller_wait(2);
                g_player_controller->request = 0;
                install_action(g_player_controller, pickup_action);
                sfx_play_panned(0x1F1, 0, SOUND_ARG);
                for (frame = 1; frame < LIMIT; frame++) {
                    scene_reverse_from_source(ROOM.first, ROOM.first_source);
                    scene_reverse_from_source(ROOM.second, ROOM.second_source);
                    controller_wait(2);
                }
                sfx_play_panned(0x1F2, 0, SOUND_ARG);
                wess_stop_all();
                field_802C1B64 = 1;
                remove_active_opponents();
                enemy_command_signals = 0;
                controller_wait(4);
                controller_remove_masked(0x70, 0xFFFF);
                controller_clone_alloc(0x15, draw_load_wait_text);
                controller_wait(4);
                arena_rewind((u32)field_802E7DC4);
                earth_boss_setup_stub_b(0x1B);
                earth_boss_setup_stub_a(ROOM.field14, field_802E7270);
                *asset = arena_bump_alloc(file_unpacked_size(ROOM.file));
                raw_file_load(ROOM.file, (void *)*asset);
                wess_stop_tag(1);
                wess_play_tagged_event_with_params(i != 2 ? 0x23F : 0x240, 1, (int)music_track_params);
                loading_text_active = 0;
                controller_clone_alloc(0x70, enemy_command_interpret);
                gameplay_hold = 0;
            } else {
                scene_advance_from_source(ROOM.first, ROOM.first_source);
                scene_advance_from_source(ROOM.second, ROOM.second_source);
            }

            g_stage_selector = i + 2;
            enemy_command_signals = 1 << i;
            for (;;) {
                other = controller_find_masked(2, 0xFFFF);
                if (other) break;
                other = controller_find_masked(3, 0xFFFF);
                if (other) break;
                controller_wait(2);
            }
            /* Keep tracking the original controller, even though the
             * loop condition checks only that a matching type exists. */
            boss_controller = other;
            while (controller_find_masked(other->type, 0xFFFF)) {
                fortress_records[i].x = other->actor->x;
                if (!other->health) {
                    boss_controller = 0;
                    fortress_records[i].parameter &= ~0x8000;
                }
                if (i == 2 && scripted_uppercut_state == 2)
                    break;
                controller_wait(2);
            }
            boss_controller = 0;
            fortress_records[i].parameter &= ~0x8000;
            if (i == 2) {
                while (scripted_uppercut_state)
                    controller_wait(2);
            } else {
                wess_stop_tag(1);
                wess_play_tagged_event_with_params(0x23E, 1, (int)music_track_params);
            }

            enemy_command_signals = 0;
            field_802E6E54 |= 1 << i;
            for (;;) {
                controller_wait(2);
                if (g_player_controller->airborne_ticks)
                    continue;
                if (i < 2 && PLAYER_X > ROOM.x)
                    break;
                if (i == 2 && PLAYER_X < field_802F15B8[2].x)
                    break;
            }

            /* Preserve the original third-room cleanup after the wait. */
            if (i == 2) {
                actor_list_remove(other->actor, &active_actors);
                palette_release(other->actor->palette + 0x80);
                controller_remove(other);
                uppercut_prop_actor = 0;
            }
            gameplay_hold = 1;
            while (ACTION != 0x303 && special_lock != 1)
                controller_wait(2);
            while (controller_find_masked(0x800, 0xFFFF))
                controller_wait(2);

            wess_stop_all();
            remove_active_opponents();
            enemy_command_signals = 0;
            controller_remove_masked(0x70, 0xFFFF);
            controller_clone_alloc(0x15, draw_load_wait_text);
            controller_wait(4);
            arena_rewind(*asset);
            earth_boss_setup_stub_b(ROOM.field14);
            earth_boss_setup_stub_a(0x1B, field_802E7270);
            field_802E7DC4 = (byte *)arena_bump_alloc(file_unpacked_size(0x22));
            raw_file_load(0x22, field_802E7DC4);
            field_802E83E4 = (byte *)arena_bump_alloc(file_unpacked_size(0x23));
            raw_file_load(0x23, field_802E83E4);
            field_802C1B64 = 0;
            loading_text_active = 0;
            controller_clone_alloc(0x70, enemy_command_interpret);
            wess_stop_tag(1);
            wess_play_tagged_event_with_params(0x23E, 1, (int)music_track_params);
            enemy_command_signals = 8;
            gameplay_hold = 0;
            scene_block_active[ROOM.trigger] = 0;
            sfx_play_panned(0x1F0, 0, SOUND_ARG);
            sfx_play_panned(0x1F1, 0, SOUND_ARG);
            for (frame = 1; frame < LIMIT; frame++) {
                scene_advance_from_source(ROOM.first, ROOM.first_source);
                scene_advance_from_source(ROOM.second, ROOM.second_source);
                controller_wait(2);
            }
        }
        controller_wait(2);
    }
    controller_exit_current();
}
