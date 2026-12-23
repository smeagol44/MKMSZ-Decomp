#include "resource_calls.h"
#include "action_calls.h"
#include "scene_trigger.h"

typedef struct {
    byte pad0[0x2C];
    int x, y, z;
    byte pad38[0x10];
} Region;

typedef struct {
    byte pad0[0x6F4];
    int arg[3];
} ControllerArgs;

extern u32 arena_bump_alloc(u32 size);
extern void arena_rewind(u32 payload);
extern short undead_scorpion_flag;
extern short loading_text_active;
extern void *grunt_shot_file;
extern int trigger_window_words[];
extern Region *scene_objects;
extern byte *prison_attacker_file;
extern byte *prison_dropped_weapon_file;
extern byte *field_802C1998;
extern byte field_802C1B64;
extern byte *prison_intro_file;
extern byte *field_802E7DC4;
extern byte scene_block_active[];
extern void draw_load_wait_text(void);
extern void sfx_play_panned(int slot, int arg, int value);
extern signed char sfx_pan_at_world_x(int x);
extern void wess_stop_sequence(int);
extern short g_stage_selector;
extern void pickup_presentation_spawn(void);
extern int raw_file_load(int id, void *dst);
extern Trigger *scene_trigger;
extern short enemy_command_signals;
extern Trigger *scene_blocks;

/* This process treats +0x6F4, +0x6F8 and +0x6FC as integer slots. */
#define ARG(i) (((ControllerArgs *)g_current_controller)->arg[i])

void prison_run_passage_sequence(void)
{
    Controller *c;
    short id, slot, trigger, distance, step;

    id = ARG(0);
    slot = ARG(1);
    trigger = ARG(2);
    do {
        controller_wait(2);
        if ((player_actor->x >> 8) < (int)((u32)scene_blocks[slot].x - 203) || g_player_controller->airborne_ticks)
            continue;
        c = controller_find_masked(2, 0xFFFF);
        if (c && (c->actor->x >> 8) <= scene_blocks[slot].x)
            continue;
        c = controller_find_masked(3, 0xFFFF);
        if (c && (c->actor->x >> 8) <= scene_blocks[slot].x)
            continue;
        if (!controller_find_masked(0x806, 0xFFFF))
            break;
    } while (1);

    if (id == 0xE || id == 0x4C) {
        controller_clone_alloc(0x15, draw_load_wait_text);
        controller_wait(4);
        if (id == 0xE)
            arena_rewind((u32)prison_intro_file);
        else
            arena_rewind((u32)field_802E7DC4);
        prison_attacker_file = (byte *)arena_bump_alloc(file_unpacked_size(0x8F));
        raw_file_load(0x8F, prison_attacker_file);
        grunt_shot_file = (void *)arena_bump_alloc(file_unpacked_size(0x8E));
        raw_file_load(0x8E, grunt_shot_file);
        loading_text_active = 0;
        if (id == 0xE) {
            enemy_command_signals = 2;
            g_stage_selector = 2;
        }
        if (id == 0x4C) {
            enemy_command_signals = 8;
            g_stage_selector = 4;
        }
    }
    if (id == 0xE1) {
        field_802C1B64 = 1;
        enemy_command_signals = 0;
        controller_wait(4);
        controller_clone_alloc(0x15, draw_load_wait_text);
        controller_wait(4);
        arena_rewind((u32)prison_attacker_file);
        field_802E7DC4 = (byte *)arena_bump_alloc(file_unpacked_size(0x22));
        raw_file_load(0x22, field_802E7DC4);
        loading_text_active = 0;
        enemy_command_signals = 0;
        field_802C1B64 = 0;
    }
    if (id == 0x87) {
        if (undead_scorpion_flag) {
            controller_clone_alloc(0x15, draw_load_wait_text);
            controller_wait(4);
            arena_rewind((u32)field_802C1998);
            prison_dropped_weapon_file = (byte *)arena_bump_alloc(file_unpacked_size(0x90));
            raw_file_load(0x90, prison_dropped_weapon_file);
            grunt_shot_file = (void *)arena_bump_alloc(file_unpacked_size(0x8E));
            raw_file_load(0x8E, grunt_shot_file);
            loading_text_active = 0;
            undead_scorpion_flag = 0;
        }
        enemy_command_signals = 0x40;
    }

    distance = 0;
    step = 0;
    sfx_play_panned(0x12B, 0, sfx_pan_at_world_x(scene_objects[id].x));
    do {
        if (distance >= 108) {
            scene_block_active[slot] = 0;
            scene_trigger[trigger].active = 0;
            trigger_window_words[0] = 0;
        }
        step += 2;
        if (distance + step > 218)
            step = 218 - distance;
        scene_objects[id].z += (u32)step;
        distance += step;
        controller_wait(2);
    } while (distance != 218);
    wess_stop_sequence(0x6B);
    if (id == 0xE) {
        ARG(0) = 0xE1;
        ARG(1) = 0x11;
        ARG(2) = 4;
        controller_clone_alloc(0x15, prison_run_passage_sequence);
    }
    if (id == 0xE1) {
        while (player_actor->x <= 0x25FA9B)
            controller_wait(2);
        scene_block_active[slot] = 1;
        scene_blocks[slot].x -= 101U;
        scene_trigger[5].active = 1;

        distance = 0;
        step = 0;
        sfx_play_panned(0x12B, 0, sfx_pan_at_world_x(scene_objects[id].x));
        do {
            step += 2;
            if (distance + step > 218)
                step = 218 - distance;
            scene_objects[id].z -= (u32)step;
            distance += step;
            controller_wait(2);
        } while (distance != 218);
        wess_stop_sequence(0x6B);
        enemy_command_signals = 4;
        ARG(0) = 0x4C;
        ARG(1) = 0x12;
        ARG(2) = 6;
        controller_clone_alloc(0x15, prison_run_passage_sequence);
        g_stage_selector = 3;
        controller_clone_alloc(0x15, pickup_presentation_spawn);
    }
    controller_exit_current();
}
