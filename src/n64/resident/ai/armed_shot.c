#include "action_calls.h"
#include "target_access.h"

extern byte *grunt_shot_file, *field_802E823C;
extern int traits_by_kind[];
extern void grunt_shot_process(void), debris_run_piece(void);
extern void actor_set_velocity_from_opponent(Controller *, Actor *, int);

typedef struct {
    u32 x, y, vx, vy, draw_offset_x, draw_offset_y, roll;
    int recoil;
    int offset_x, offset_y;
} ShotRecord;
typedef char check_shot_row[sizeof(ShotRecord) == 40 ? 1 : -1];

void grunt_fire_shot(int sequence, byte *table, int strike)
{
    Actor *actor = g_current_controller->actor;
    int i, j, speed;
    u32 last, floor;
    int index;
    ShotRecord *shot;
    Controller *child;

    action_begin(actor);
    animation_select_stream(1, sequence);
    for (i = 0; i < 3; i++) {
        animation_advance((byte *)actor);
        controller_wait(2);
    }

    /* The table has one row per armed kind. The clone inherits the
     * two offsets and kind, then receives the other words directly. */
    index = g_current_controller->actor->kind - 21;
    shot = (ShotRecord *)(index * sizeof(ShotRecord) + (u32)table);
    g_current_controller->arg0 = shot->offset_x;
    g_current_controller->arg1 = (struct Pickup *)shot->offset_y;
    g_current_controller->args[0] = g_current_controller->actor->kind;
    child = controller_clone_alloc(0x806, grunt_shot_process);
    /* Preserve attempted guest stores even if the allocator returned zero. */
    TARGET_AT(u32, child, 0x680) = shot->x;
    TARGET_AT(u32, child, 0x684) = shot->y;
    TARGET_AT(u32, child, 0x688) = shot->vx;
    TARGET_AT(u32, child, 0x68C) = shot->vy;
    TARGET_AT(u32, child, 0x690) = shot->draw_offset_x;
    TARGET_AT(u32, child, 0x694) = shot->draw_offset_y;
    last = shot->roll;
    TARGET_AT(int, child, 0x69C) = strike;
    TARGET_AT(u32, child, 0x698) = last;

    speed = shot->recoil;
    for (i = 0; i < 20; i++) {
        actor_set_velocity_from_opponent(g_current_controller, actor, speed);
        speed -= speed >> 2;
        if (speed < 0) speed = 0;
        controller_wait(1);
        if (i == 2)
            animation_advance((byte *)actor);
        if (i == 5)
            animation_advance((byte *)actor);
    }
    for (j = 0; j < 4; j++)
        controller_wait(1);
    animation_play_phase(4);

    if (actor->kind == 24 && g_player_controller->action == 0x610) {
        register Controller *owner __asm__("$5");

        actor->base = grunt_shot_file;
        g_current_controller->actor->kind = 20;
        animation_select_stream(0, 0);
        actor->descriptor = (u32 *)g_current_controller->stream;
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y;
        child = controller_clone_alloc(0x207, debris_run_piece);

        owner = g_current_controller;
        floor = owner->floor_y + 0xB900U;
        TARGET_AT(byte *, child, 0x684) = field_802E823C;
        TARGET_AT(u32, child, 0x690) = 1;
        TARGET_AT(u32, child, 0x688) = 0x19134;
        TARGET_AT(u32, child, 0x68C) = 0;
        TARGET_AT(u32, child, 0x680) = floor;
        actor->render &= ~0x100;
        owner->trait_flags &= 1;
        owner->trait_flags |= traits_by_kind[owner->actor->kind];
    }
}
