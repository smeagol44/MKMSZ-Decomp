/* Earth lift cycle with the slot 6 actor. The selector result is not
 * checked, so every access to that actor goes through a guest record. The
 * failure path is in docs/campaigns/omega/15/omega15-shared.md. */
#include "action_calls.h"
#include "target_access.h"
#include "scene_block.h"
#include "earth_regions.h"
#include "trigger_switch.h"
#include "stage_sound.h"

extern short D_800C114E, field_8009FBE8;
extern int field_802F5E28, field_802C0FF0, field_8009A8E4, field_8009A8D8;
extern Controller *field_800C11CC;
extern Trigger *scene_trigger;
extern signed char earth_802F5520;
extern byte *pickup_resources;
extern u16 pickup_state;
extern StageSound field_80111EB8;
extern int palette_new(byte *, short, short), texture_acquire(short, short);
extern void palette_release(short), texture_release(int);
extern void earth_oscillate_slot6_velocity(void), player_process(void);
extern void earth_wait_to_enable_trigger_9(void), camera_shake_single_tick(void);
extern void sfx_play_panned(int, int, int), wess_stop_tag(int);
extern signed char sfx_pan_at_world_x(int);
extern int earth_check_boss_lift_contact(void), earth_player_near_lift_y(void);

extern int field_80111E0C;

#define WINDOW (*(TriggerWindow *)((u32)mode - 0x10))
#define SELF g_current_controller
/* Both are zero when the selector found no free actor. */
#define OWN TARGET_RECORD(Actor, SELF->actor)
#define OWNED TARGET_RECORD(Actor, owner->actor)
#define LIFT scene_objects[0xDD]
#define SHIFT(delta) { \
    scene_objects[0xDE].y += delta; \
    scene_objects[0xDF].y += delta; \
    scene_objects[0xE0].y += delta; \
    LIFT.y += delta; \
    scene_floors[11].y += delta; \
    scene_blocks[46].y += delta; \
    scene_blocks[33].y += delta; \
    scene_blocks[47].y += delta; \
}
#define SHAKE(ticks) { \
    SELF->args[6] = one; \
    SELF->args[7] = ticks; \
    controller_clone_alloc(0x15, camera_shake_single_tick); \
    sfx_play_panned(0xBB, 0, sfx_pan_at_world_x(LIFT.x)); \
}
#define RESTORE() { \
    field_8009A8E4 = 0x9400; \
    field_8009FBE8 = 0; \
    WINDOW.x_mode = 0; \
    WINDOW.y_mode = one; \
    WINDOW.y = normal; \
    WINDOW.max_y = normal; \
    WINDOW.min_y = normal; \
    view_scale = 0x200; \
}

void func_802EF3F0(void)
{
    Controller *child;
    /* GCC 2.7.2 schedules the three window invariants across slot setup.
     * The current owner and slot stream offset use a2 and a3 locally. */
    register int normal __asm__("$20");
    register int one __asm__("$21");
    register Controller *owner __asm__("$6");
    int palette, texture, delta, count;
    u32 *table;
    register u32 offset __asm__("$7");
    register int *mode __asm__("$19");

    D_800C114E = 0xDD;
    scene_blocks[46].y += 8;
    scene_blocks[46].height -= 8;
    scene_blocks[33].y += 8;
    scene_blocks[33].height -= 8;
    scene_blocks[33].width -= 76;
    scene_blocks[47].y += 8;
    scene_blocks[47].height -= 8;
    /* Direct allocation bypasses cache. The later release is cached. */
    palette = palette_new(pickup_resources + 0x116C, 256, 0);
    texture = texture_acquire(22, 23);
    table = (u32 *)pickup_resources;
    actor_from_selector(&table[6], 0, pickup_resources, 1);
    mode = &trigger_window.x_mode;
    one = 1;
    normal = 0xE6C00;
    owner = g_current_controller;
    OWNED->texture_copy = texture;
    OWNED->x = 0x238D00;
    OWNED->y = 0xF1E00;
    OWNED->layer = field_802C0FF0 - 1;
    OWNED->fieldD8 = 108;
    OWNED->render = 0x40;
    OWNED->flags = 2;
    OWNED->palette = palette - 128;
    offset = table[6];
    owner->stream = pickup_resources + offset;
    actor_list_insert(owner->actor, &active_actors);
    animation_advance((byte *)SELF->actor);
    child = controller_clone_alloc(0x15, earth_oscillate_slot6_velocity);
    for (;;) {
        offset = ((u32 *)pickup_resources)[6];
        SELF->stream = pickup_resources + offset;
        animation_advance((byte *)SELF->actor);
        while (!earth_802F5520) {
            if (player_actor->x > 0x2309C6 && g_player_controller->action == 0x30C &&
                !(player_actor->render & 0x10))
                break;
            if ((*g_player_controller->input & 2) && g_player_controller->action == 0x303 &&
                !(player_actor->render & 0x10) && player_actor->x > 0x2309C6) {
                pickup_state = 0x30C;
                g_player_controller->request = 0x16;
                install_action(g_player_controller, player_process);
            }
            controller_wait(2);
        }
        animation_play_phase(4);
        pickup_state = 0;
        if (!earth_802F5520) {
            WINDOW.min_x = 0x20E1F8;
            WINDOW.max_x = 0x20E1F8;
            WINDOW.x = 0x20E1F8;
            field_8009FBE8 = one;
            WINDOW.x_mode = one;
            WINDOW.min_y = 0xD9490;
            WINDOW.max_y = 0xD9490;
            view_scale = 0x480;
        }
        delta = 16;
        sfx_play_panned(0xC1, 11, sfx_pan_at_world_x(LIFT.x));
        while (LIFT.y < field_802F5E28) {
            if (LIFT.y + delta > field_802F5E28)
                delta = field_802F5E28 - LIFT.y;
            SHIFT(delta);
            if (earth_check_boss_lift_contact())
                break;
            if (!earth_802F5520)
                delta += 4;
            controller_wait(2);
        }
        if (earth_802F5520) {
            SHAKE(one);
            actor_list_remove(SELF->actor, &active_actors);
            texture_release((short)OWN->texture_copy);
            palette_release(OWN->palette + 128);
            controller_remove(child);
            controller_exit_current();
        }
        SHAKE(3);
        if (LIFT.y == field_802F5E28) {
            controller_wait(120);
            RESTORE();
        }
        field_80111EB8.params.kind = 0;
        func_80064EC8(0xC0, 11, 0, &field_80111EB8.params);
        count = 0;
        delta = -2;
        while (LIFT.y > field_802F5E28 - 800) {
            if (LIFT.y + delta < field_802F5E28 - 800)
                delta = field_802F5E28 - 800 - LIFT.y;
            SHIFT(delta);
            if (earth_player_near_lift_y() && scene_trigger[9].active) {
                scene_trigger[9].active = 0;
                field_80111E0C = 0x400;
                controller_clone_alloc(0x15, earth_wait_to_enable_trigger_9);
            }
            if (count == 90 && field_8009FBE8 &&
                (!field_8009A8D8 || field_800C11CC->field654)) {
                RESTORE();
            }
            controller_wait(2);
            field_80111EB8.params.field5 = (LIFT.x - (player_actor->x >> 8)) / 19 + 63;
            count++;
            if ((player_actor->x >> 8) >= 0x1A37)
                field_80111EB8.params.field4 = 100;
            else
                field_80111EB8.params.field4 = 0;
            wess_queue_tag_update(11, &field_80111EB8);
        }
        wess_stop_tag(11);
        animation_play_phase(4);
    }
}
