#include "model_grid.h"
#include "damage.h"
#include "action_calls.h"
typedef struct {
    byte pad[0x2C];
    int x, y;
    byte pad34[0x14];
} Block;
typedef struct {
    int x, y, z, width, height;
    byte pad14[0x28];
} Trigger;
typedef struct {
    u16 count;
    byte pad2[6];
} CounterView;
typedef struct {
    byte pad[0x6F4];
    int word[10];
} ControllerArgs;
extern Block *scene_objects;
extern Trigger *scene_blocks;
extern CounterView field_801AE724[];
extern byte scene_block_active[];
extern int debris_floor_y;
extern int front_layer;
extern int gameplay_hold;
extern short field_802F2448[], field_802F2454[];
extern int field_802F26E8[];
extern int actor_top_fixed(Actor *), actor_bottom_fixed(Actor *);
extern void pad_schedule_pulses(short, short, short, short, u16, u16, u16, u16);
extern void continue_panel_run(void), camera_shake_unit_amplitude(void), reaction_hazard_hit(void);
extern void debris_run_piece_f90(void), debris_run_piece_fbc(void), debris_run_piece_f98(void);
extern void fighter_wait_forever(void);
extern signed char sfx_pan_at_world_x(int);
extern int scene_advance_from_source(int, int);

#define DIST(a, b) ((a) - (b) < 0 ? (b) - (a) : (a) - (b))
#define REC scene_objects[id]
#define TRIG scene_blocks[k]
#define ARG(i) (((ControllerArgs *)g_current_controller)->word[i])
#define OVERLAPS(a)                                                                           \
    (REC.y - 0x32 <= (a->y >> 8) &&                                                     \
     (REC.x - 0x4C) << 8 <= actor_right_fixed(a) &&                                     \
     (REC.x + 0x4C) << 8 >= actor_left_fixed(a))
#define INSIDE(a) ((REC.x - 0x4C) << 8 < a->x && a->x < (REC.x + 0x4C) << 8)

static inline void push_back(Controller *pc, int x)
{
    pc->args[6] = x;
    pc->saved_entry = reaction_hazard_hit;
    actor_install_reaction((int)reaction_hazard_hit, pc);
}

/* Process (overlay_prison). args[6] is a slot: record id from field_802F2448,
   trigger index from field_802F2454, busy flag in field_802F26E8. Each frame
   r = scene_advance_from_source(id, 0x34) (hypothesis: an animation/state step of the
   record). While r == 0x10 the record's x +-0x4C column removes enemy
   controllers 2..3 inside it (effect clone spawn_contact_burst) or pushes them back
   (reaction_hazard_hit), and does the same to the player, who on a hit gets effect
   clones, action 0x502 and the action fighter_wait_forever. Other r values move the
   trigger box in y; r >= 0x32 clears the busy flag and ends the process. */
void prison_run_crusher(void)
{
    u16 damage;
    u32 slot;
    int grabbed = 0;
    u16 hit = 0;
    short mask = 0;
    int id, k;
    short n;
    int r;
    Controller *c;

    slot = g_current_controller->args[6];
    damage = (difficulty + 2) * 4;
    id = field_802F2448[slot];
    k = field_802F2454[slot];
    field_802F26E8[slot] = 1;
    scene_block_active[k] = 0;
    for (;;) {
        r = scene_advance_from_source(id, 0x34);
        if (r == 0x10) {
            for (n = 0; n < 2; n++) {
                c = controller_find_masked(n + 2, 0xFFFF);
                if (!c || model_grid_gate == (u32)c) continue;
                if (c->action == 0x504 || c->action == 0x502) continue;
                if (!OVERLAPS(c->actor)) continue;
                if (INSIDE(c->actor)) {
                    gameplay_sfx_wrapper(0x1A, 0, sfx_pan_at_world_x(REC.x));
                    ARG(5) = 9;
                    ARG(4) = c->actor->z;
                    ARG(0) = actor_left_fixed(c->actor);
                    ARG(1) = actor_right_fixed(c->actor);
                    ARG(2) = actor_top_fixed(c->actor);
                    ARG(3) = actor_bottom_fixed(c->actor);
                    controller_clone_alloc(0x15, spawn_contact_burst)->actor = c->actor;
                    field_801AE724[c->actor->spawn_slot].count--;
                    actor_list_remove(c->actor, &active_actors);
                    controller_remove(c);
                } else if (!((mask >> n) & 1)) {
                    mask |= 1 << n;
                    controller_apply_damage(c, &damage);
                    push_back(c, REC.x << 8);
                }
            }
        }
        if (r == 0x10 && OVERLAPS(player_actor) && g_player_controller->action != 0x502 &&
            g_player_controller->action != 0x509) {
            if (INSIDE(player_actor)) {
                int sum, half;
                gameplay_sfx_wrapper(0x1A, 0, sfx_pan_at_world_x(REC.x));
                player_actor->flags |= 0x8020;
                ARG(5) = 0x12;
                front_layer = 6;
                ARG(4) = player_actor->z;
                ARG(0) = actor_left_fixed(player_actor);
                ARG(1) = actor_right_fixed(player_actor);
                ARG(2) = actor_top_fixed(player_actor);
                ARG(3) = actor_bottom_fixed(player_actor);
                controller_clone_alloc(0x15, spawn_contact_burst)->actor = player_actor;
                sum = actor_top_fixed(player_actor) + actor_bottom_fixed(player_actor);
                half = sum >> 1;
                debris_floor_y = g_player_controller->floor_y;
                ARG(0) = 0;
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
                g_player_controller->action = 0x502;
                g_player_controller->health = 0;
                gameplay_hold = 1;
                player_actor->flags |= 0x100;
                g_player_controller->request = 0;
                player_actor->velocity_x = 0;
                pad_schedule_pulses(0x19, 0x3C, 0xF, 3, 0, 6, 5, 6);
                hit = 1;
                install_action(g_player_controller, fighter_wait_forever);
            } else if (!grabbed) {
                controller_apply_damage(g_player_controller, &damage);
                grabbed = 1;
                push_back(g_player_controller, REC.x << 8);
            }
        }
        if (r == 0x10 && DIST(REC.x, player_actor->x >> 8) < 1000) {
            scene_block_active[k] = 1;
            gameplay_sfx_wrapper(0x114, 0, sfx_pan_at_world_x(REC.x));
            g_current_controller->actor = (Actor *)1;
            g_current_controller->args[6] = 1;
            controller_clone_alloc(0x15, camera_shake_unit_amplitude);
            {
                /* The ROM reloads the spilled u16 into $t2 and copies it to
                   $v0 before the test: a short copy reproduces that. */
                short h = hit;
                if (h) {
                    controller_wait(0xD2);
                    continue_panel_run();
                    controller_exit_current();
                }
            }
            pad_schedule_pulses(5, 0x3C, 6, 3, 0, 6, 5, 2);
        }
        if (r == 0x1B)
            TRIG.y -= 0x59;
        if (r == 0x1D)
            TRIG.y -= 0xD1;
        if (r == 0x21) {
            TRIG.y += 0x12A;
            scene_block_active[k] = 0;
        }
        if (r == 0xF && OVERLAPS(player_actor) &&
            actor_top_fixed(player_actor) - (player_actor->body_height << 9) < -0x6400) {
            player_actor->previous_y = player_actor->y;
            player_actor->y += -0x6400 - (actor_top_fixed(player_actor) - (player_actor->body_height << 9));
            if ((int)player_actor->velocity_y < 0)
                player_actor->velocity_y = 0;
        }
        if (r >= 0x32) {
            scene_advance_from_source(id, 0x34);
            field_802F26E8[slot] = 0;
            controller_exit_current();
        }
        controller_wait(2);
    }
}
