/* Shared helpers of boss encounters. */
#include "action_calls.h"
#include "encounter_pose.h"
#include "contact_bounds.h"
#include "stage_sound.h"
#include "actors.h"
#include "target_access.h"

#define SWAP32(x)                                                                             \
    (((x) >> 24) | (((int)(x) >> 8) & 0xFF00) | (((x) << 8) & 0xFF0000) | (((x) << 24) & 0xFF000000))
extern Actor *encounter_actor;
extern void transition_to_mapped_stage(void);
extern Controller *controller_find_masked(u16, u16);
extern int actor_faces_player(void);
extern signed char sfx_pan_at_fixed_x(int x);
extern void controller_wait(int ticks);
extern int earth_boss_active;
extern byte D_80037C80[];
extern byte D_8006BCD0[];
extern byte field_800B12DC[];
extern int random_uniform(unsigned int);
extern void controller_swap(Controller *, Controller *);
extern void effect_create_actor(int, byte *, int, int, int, int);
enum { DUST_LIFT = 0xA00, DUST_GROUP = 5 };
/* effect_create_actor publishes its result in +6E0 and can leave it zero.
 * The store is made anyway. */
#define CREATE_DUST(distance) { \
    int x = encounter_actor->x; \
    effect_create_actor(3, field_800B12DC, \
                        !(encounter_actor->render & 0x10) ? x - (distance) : x + (distance), \
                        encounter_actor->y + lift, 0, 0); \
    TARGET_RECORD(Actor, g_current_controller->actor)->velocity_y = -0x1F400; \
}

void boss_wait_for_defeat(void)
{
    Controller *c;
    controller_wait(60);
    while (!(c = controller_find_masked(2, 0xFFFF)))
        controller_wait(2);
    for (;;) {
        if (!c->health) {
            controller_wait(120);
            controller_wait(120);
            controller_wait(120);
            controller_wait(120);
            controller_wait(120);
            g_current_controller->arg0 = 1;
            controller_wait(300);
            transition_to_mapped_stage();
            controller_exit_current();
        }
        controller_wait(2);
    }
}

void scene_play_poses_forward(void)
{
    int frame;
    u32 *stream = (u32 *)g_current_controller->stream;
    do {
        frame = encounter_pose_step_forward();
        controller_wait(2);
    } while (frame < (int)SWAP32(stream[1]) - 1);
}

void scene_select_pose_stream(byte *base, int index)
{
    u32 v = *(u32 *)(base + (index << 2));
    int off = SWAP32(v);
    g_current_controller->stream = base + off;
}

/* Recheck facing after each wait. Switching from frame 1 to reverse
 * selects the stream limit, including the next stream's initial bytes
 * in the last part on the three tested routes. See omega13-collision. */
int encounter_play_turn(void)
{
    int reverse = 0;
    int frame;
    u32 *stream = (u32 *)g_current_controller->stream;
    u32 word;

    do {
        if ((!reverse && (actor_faces_player() & 0xFFFF) == 0x8000) ||
            (reverse && (actor_faces_player() & 0xFFFF) == 0x4000))
            reverse ^= 1;
        if (!reverse)
            frame = encounter_pose_step_forward();
        else
            frame = encounter_pose_step_reverse();
        if (earth_boss_active != 0 && ((frame == 14 | frame == 32) || frame == 0x35)) {
            g_current_controller->actor = (Actor *)1;
            g_current_controller->args[6] = 1;
            controller_clone_alloc(0x15, D_80037C80);
            D_802C1188.trigger.flags = TRACK_PARAM_CONTROL15;
            D_802C1188.trigger.control15 = 1;
            sfx_play_tagged(0xBB, 0, sfx_pan_at_fixed_x(encounter_actor->x), &D_802C1188);
            if (frame == 32)
                g_current_controller->args[6] = 6;
            else
                g_current_controller->args[6] = 11;
            controller_clone_alloc(0x15, D_8006BCD0);
            g_current_controller->actor = encounter_actor;
        }
        controller_wait(2);
    } while ((!reverse && frame < (int)(((stream[1] >> 24) | (((int)stream[1] >> 8) & 0xff00) |
                           ((stream[1] << 8) & 0xff0000) | ((stream[1] << 24) & 0xff000000)) - 1)) ||
             ((reverse != 0) & (frame >= 2)));
    return reverse;
}

/* Raise one puff at the near distance in front of the boss, then more at
 * random distances up to the far one, with a pause after every fifth.
 * Each fifth also moves the near puff's controller. Any style other than
 * the two below uses the caller's s1, s6 and s4 as they arrive. */
void boss_spawn_dust_line(void)
{
    register int near_in __asm__("$17");
    register int far_in __asm__("$22");
    register int count_in __asm__("$20");
    int nearest, farthest, count, i, lift;
    Actor *first;

    __asm__("" : "=r"(near_in), "=r"(far_in), "=r"(count_in));
    nearest = near_in;
    farthest = far_in;
    count = count_in;
    if (g_current_controller->args[6] == 0x42) {
        nearest = 0x12C00;
        farthest = 0x1F400;
        count = 10;
    }
    if (g_current_controller->args[6] == 0x45) {
        nearest = 0x3200;
        farthest = 0x1F400;
        count = 10;
    }
    lift = DUST_LIFT;
    g_current_controller->actor = 0;
    CREATE_DUST(nearest)
    first = g_current_controller->actor;
    g_current_controller->args[6] = (u32)g_current_controller->next;
    for (i = 0; i < count; i++) {
        int distance;

        g_current_controller->actor = first;
        distance = nearest + random_uniform(farthest - nearest);
        CREATE_DUST(distance)
        if ((i + 1) % DUST_GROUP == 0) {
            controller_swap((Controller *)g_current_controller->args[6], g_current_controller->next);
            controller_wait(10);
            g_current_controller->actor = 0;
            CREATE_DUST(nearest)
            first = g_current_controller->actor;
            g_current_controller->args[6] = (u32)g_current_controller->next;
        }
    }
    controller_swap((Controller *)g_current_controller->args[6], g_current_controller->next);
    controller_exit_current();
}

int encounter_test_pose_region(EncounterRegion *region, short force)
{
    u32 off;
    int fx, x;
    if (!force && g_player_controller->action == 0x503) return 0x4000;
    off = POSE_OFFSET(prison_bridge_boss_pose[region->part].x, 0x70);
    fx = encounter_actor->x;
    if (!(encounter_actor->render & 0x10)) x = (int)(fx - off) >> 8;
    else x = (int)(off + fx) >> 8;
    return player_overlaps_encounter_region(region, x,
        (int)(POSE_OFFSET(prison_bridge_boss_pose[region->part].y, 0x70) + encounter_actor->y) >> 8);
}
