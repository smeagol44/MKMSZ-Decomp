#include "action_calls.h"
#include "scene_trigger.h"

extern void controller_remove_masked(u16, u16);
extern byte field_8009F988[];
extern int field_800EEC1C, field_80111E08;
extern byte *field_80291C10;
extern int scene_advance_frame(int id), scene_reverse_frame(int id);
extern void sfx_play_panned(int slot, int arg, int value);
extern signed char sfx_pan_at_world_x(int x);
extern void enemy_command_interpret(void);
extern u16 g_stage_selector;
extern void pickup_action(void), pickup_presentation_spawn(void);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern Trigger *scene_trigger;
extern u32 stage_awards;

typedef struct {
    byte pad0[0x18];
    int frame[8];
    short field38, count;
    int *frames;
    int field40, index;
} Region;

typedef struct {
    int field0, field4;
    byte pad8[0x34];
} Record3C;

typedef char check_region[sizeof(Region) == 0x48 ? 1 : -1];
typedef char check_record3c[sizeof(Record3C) == 0x3C ? 1 : -1];
extern Region *scene_objects;
extern Record3C *scene_blocks;

/* Reusing offset first for the address of the stream word retains the
 * second base read at offset zero. The resulting offset gates motion. */
#define PLAYER_STREAM(pos, rate) \
    offset = (int)(field_80291C10 + pos); \
    offset = *(int *)offset; \
    g_player_controller->field6A6 = rate; \
    g_player_controller->timer = 1; \
    g_player_controller->stream = field_80291C10 + offset

void earth_open_first_award_gate(void)
{
    int offset, i, frame, saved4;

    scene_objects[0x390].index = 0;
    scene_advance_frame(0x390);
    while (!(stage_awards & 1))
        controller_wait(2);
    field_800EEC1C = 1;
    g_player_controller->request = 0x16;
    install_action(g_player_controller, pickup_action);
    field_800BF308 = 1;
    offset = 0;
    actor_set_input_map(player_actor, (int)field_8009F988);
    controller_remove_masked(0x53, 0xFFFF);
    controller_remove_masked(0x70, 0xFFFF);
    saved4 = scene_blocks[14].field4;
    i = 1;
    sfx_play_panned(0xCA, 0, sfx_pan_at_world_x(scene_objects[0x390].frame[5]));
    for (; i < scene_objects[0x390].count - 1; i++) {
        frame = scene_advance_frame(0x390);
        if (frame < 21)
            scene_blocks[14].field0 += 10;
        if (frame == 21) {
            scene_blocks[14].field0 -= 200;
            scene_blocks[14].field4 -= 287;
        }
        if (((frame >= 6) & !offset) && g_player_controller->action == 0x303) {
            if (player_actor->render & 0x10) {
                PLAYER_STREAM(0xC, 1);
                controller_wait(8);
            }
            PLAYER_STREAM(4, 3);
            player_set_horizontal_velocity((byte *)player_actor, 0x2ECC0);
        }
        if (player_actor->x > 0x48DFF) {
            PLAYER_STREAM(0, 3);
            player_set_horizontal_velocity((byte *)player_actor, 0);
        }
        controller_wait(4);
    }
    if (player_actor->field14) {
        while (player_actor->x <= 0x48DFF)
            controller_wait(2);
        PLAYER_STREAM(0, 3);
        player_set_horizontal_velocity((byte *)player_actor, 0);
    }
    scene_blocks[14].field0 = 0x370;
    scene_blocks[14].field4 = saved4;
    scene_objects[0x54].field38 = scene_objects[0x391].field38 + 1;
    sfx_play_panned(0xCA, 0, sfx_pan_at_world_x(scene_objects[0x390].frame[5]));
    for (i = 1; i < scene_objects[0x390].count - 1; i++) {
        scene_reverse_frame(0x390);
        controller_wait(4);
    }
    field_800BF308 = 0;
    field_800EEC1C = 0;
    scene_trigger[16].active = 1;
    controller_clone_alloc(0x70, enemy_command_interpret);
    g_stage_selector = 3;
    controller_clone_alloc(0x15, pickup_presentation_spawn);
    field_80111E08 = 0;
    scene_trigger[1].active = 1;
    controller_exit_current();
}
