#include "model_grid.h"
#include "damage.h"
#include "action_calls.h"
#include "scene_trigger.h"
/* Temple overlay functions. Struct views below cover only the observed
 * offsets; their names are analysis labels, not original names. */
typedef struct {
    short v[3];
} Vertex;
typedef struct {
    struct {
        short index;
        byte pad2[6];
    } corner[4];
    byte pad20[4];
} Face;
typedef struct {
    int count;
    Face *faces;
} FaceList;
typedef struct {
    byte pad[0x5A00];
    FaceList field5A00;
    byte pad5A08[0x160];
    FaceList field5B68;
    byte pad5B70[0x40];
    FaceList field5BB0;
} FaceSet;
typedef struct {
    byte pad[0x500];
    Vertex *field500;
    byte pad504[0x10];
    Vertex *field514, *field518;
} VertexSet;
extern VertexSet *field_800BF28C;
extern FaceSet *scene_objects;
extern Trigger *scene_trigger;

/* Corner k, component j of face i. */
#define BLEND(k, j)                                                                           \
    field_800BF28C->field514[dst[i].corner[k].index].v[j] =                                   \
        ((0x100 - (t & 0xFF)) * field_800BF28C->field518[from[i].corner[k].index].v[j] +      \
         (t & 0xFF) * field_800BF28C->field500[to[i].corner[k].index].v[j]) >> 8
#define BLEND_CORNER(k) BLEND(k, 0); BLEND(k, 1); BLEND(k, 2)

/* Started by temple_run_trigger_13_action (controller_clone_alloc 0x15). Waits until the
 * player is above y 0x3FB87, then blends three face lists' vertices:
 * dst = ((0x100 - t) * from + t * to) >> 8, with t bouncing between 0 and
 * 0x100 in steps of 0x30 until three bounces. Two further volatile words
 * occupy 0x14 and 0x18 of the original frame and are never accessed. */
void temple_blend_trigger_action_vertices(void)
{
    volatile int i;
    volatile int unused14, unused18;
    volatile int count;
    volatile int t = 0;
    volatile int dt = 0x30;
    Face *dst, *from, *to;
    int n;

    while (player_actor->y <= 0x3FB87) {
        if (g_player_controller->action == 0x503) {
            scene_trigger[27].active = 1;
            scene_trigger[22].active = 1;
        }
        controller_wait(2);
    }
    count = scene_objects->field5B68.count;
    dst = scene_objects->field5B68.faces;
    from = scene_objects->field5BB0.faces;
    to = scene_objects->field5A00.faces;
    if (count != scene_objects->field5BB0.count || count != scene_objects->field5A00.count)
        controller_exit_current();
    n = 3;
    t = 0;
    for (;;) {
        t += dt;
        if (t < 0 || t > 0x100) {
            dt = -dt;
            n--;
            t += dt;
        }
        for (i = 0; i < count; i++) {
            BLEND_CORNER(0);
            BLEND_CORNER(1);
            BLEND_CORNER(2);
            BLEND_CORNER(3);
        }
        if (n == 0) break;
        if (t == 0x30) controller_wait(2);
        controller_wait(2);
    }
    controller_exit_current();
}

typedef struct {
    int field0;
    Face *field4;
    byte pad8[0x24];
    int field2C, field30;
    byte pad34[0x14];
} Block;
typedef struct {
    int x, y, field8, width, height;
    byte pad14[0x28];
} WallBox;
typedef struct {
    byte pad[0x14];
    int field14;
    byte pad18[0xA0];
} Record;
typedef struct {
    u16 count;
    byte pad2[6];
} CounterView;
typedef struct {
    byte pad[0x6F4];
    int word[10];
} ControllerArgs;
extern WallBox *scene_blocks;
extern Record *field_80111FF0;
extern CounterView field_801AE724[];
extern byte field_800C2458[];
extern int field_800C11A0;
extern int actor_top_fixed(Actor *), actor_bottom_fixed(Actor *);
extern void pad_schedule_pulses(short, short, short, short, u16, u16, u16, u16);
extern void continue_panel_run(void), player_crushed_action(void), camera_shake_unit_amplitude(void), reaction_hazard_hit(void);
extern void func_8005DF48(void), func_8005E530(void), func_8005E7F4(void);
extern signed char sfx_pan_at_fixed_x(int), sfx_pan_at_world_x(int);
extern void temple_launch_five_effects(int);

#define ABS(v) ((v) < 0 ? -(v) : (v))
#define DIST(a, b) ((a) - (b) < 0 ? (b) - (a) : (a) - (b))
/* The actor's box overlaps the record's column (x field2C +-100, y range of
 * the trigger box). */
#define OVERLAPS(a)                                                                           \
    ((REC.field2C - 100) << 8 <= actor_right_fixed(a) &&                                      \
     (REC.field2C + 100) << 8 >= actor_left_fixed(a) &&                                       \
     TRIG.y << 8 >= actor_top_fixed(a) - 0xD800 &&                                            \
     (TRIG.y - TRIG.height) << 8 <= actor_bottom_fixed(a) - 0xD800)
/* Restart a controller at reaction_hazard_hit with the trigger x as argument. */
#define PUSH_BACK(ctrl) push_back(ctrl, TRIG.x << 8)
/* scene_objects viewed as an array of 0x48-byte records (see FaceSet above
 * for the other view of the same pointer). */
#define REC (((Block *)scene_objects)[id])
#define TRIG scene_blocks[k]
#define ARG(i) (((ControllerArgs *)g_current_controller)->word[i])

static inline void push_back(Controller *pc, int x)
{
    pc->saved_entry = reaction_hazard_hit;
    pc->args[6] = x;
    actor_install_reaction((int)reaction_hazard_hit, pc);
}

/* Process; args[6] selects record 0x137..0x13A (trigger 0x16..0x19), args[7]
 * is a height. Lowers the record and its trigger by that height, then loops:
 * wait until the player is level with it and within 100 units in x, raise it
 * in growing steps while removing (or pushing back with reaction_hazard_hit)
 * controllers whose box overlaps it, spawn effects and hit the player when
 * the player is inside the column, then lower it back after the actor-field
 * delay. Behaviour description is a hypothesis from the observed calls. */
void temple_run_crushing_column(void)
{
    u16 damage = (difficulty + 2) * 4;
    u32 delay;
    int hits = 0;
    int id = g_current_controller->args[6];
    int depth = g_current_controller->args[7];
    int k;
    int ty, top;
    int d, n, mask, grabbed, step;
    Controller *c;

    if (id == 0x137)
        k = 0x16;
    else if (id == 0x138)
        k = 0x17;
    else if (id == 0x139)
        k = 0x18;
    else if (id == 0x13A)
        k = 0x19;
    delay = (u32)g_current_controller->actor;
    ty = REC.field30;
    TRIG.y = REC.field30 = ty - depth;
    field_800C2458[k] = 1;
    top = ty;
    controller_wait(((u16 *)&g_current_controller->stream)[1]);
    for (;;) {
        do {
            controller_wait(1);
            d = 0xFF;
            if (g_player_controller->action != 0x502) {
                int py = player_actor->y >> 8, dy;
                if (top - py >= 0) dy = top - py; else dy = py - top;
                if (dy < 4) {
                    if (REC.field2C > (player_actor->x >> 8))
                        d = ABS(REC.field2C - (actor_right_fixed(player_actor) >> 8));
                    else
                        d = ABS((actor_left_fixed(player_actor) >> 8) - REC.field2C);
                }
            }
        } while (d > 100);
        controller_wait(10);
        mask = 0;
        grabbed = 0;
        step = 0x10;
        do {
            REC.field30 += step;
            TRIG.y += step;
            if (top < REC.field30) {
                REC.field30 = top;
                TRIG.y = ty;
            }
            for (n = 0; n < 4; n++) {
                c = controller_find_masked(n + 2, 0xFFFF);
                if (!c || model_grid_gate == (u32)c) continue;
                if (!OVERLAPS(c->actor)) continue;
                if (c->action == 0x504 || c->action == 0x502) continue;
                if (c->field69C) {
                    c->field69C &= 0x7FFF;
                    field_80111FF0[c->field69C].field14 &= ~0x4000;
                }
                if (REC.field2C - 100 < (c->actor->x >> 8) && (c->actor->x >> 8) < REC.field2C + 100) {
                    ARG(5) = 9;
                    ARG(4) = c->actor->z;
                    ARG(0) = actor_left_fixed(c->actor);
                    ARG(1) = actor_right_fixed(c->actor);
                    ARG(2) = actor_top_fixed(c->actor);
                    ARG(3) = actor_bottom_fixed(c->actor);
                    controller_clone_alloc(0x15, spawn_contact_burst)->actor = c->actor;
                    gameplay_sfx_wrapper(0x1A, 0, sfx_pan_at_fixed_x(c->actor->x));
                    field_801AE724[c->actor->fieldF8].count--;
                    actor_list_remove(c->actor, &active_actors);
                    controller_remove(c);
                } else if (!((mask >> n) & 1)) {
                    mask |= 1 << n;
                    controller_apply_damage(c, &damage);
                    PUSH_BACK(c);
                }
            }
            if (g_player_controller && g_player_controller->action != 0x502 &&
                g_player_controller->action != 0x509 && g_player_controller->field654 &&
                OVERLAPS(player_actor)) {
                if (REC.field2C - 100 < (g_player_controller->actor->x >> 8) &&
                    (g_player_controller->actor->x >> 8) < REC.field2C + 100) {
                    int sum, half;
                    player_actor->flags |= 0x8000;
                    ARG(5) = 0x12;
                    ARG(4) = player_actor->z;
                    ARG(0) = actor_left_fixed(player_actor);
                    ARG(1) = actor_right_fixed(player_actor);
                    ARG(2) = actor_top_fixed(player_actor);
                    ARG(3) = actor_bottom_fixed(player_actor);
                    controller_clone_alloc(0x15, spawn_contact_burst)->actor = player_actor;
                    sum = actor_top_fixed(player_actor) + actor_bottom_fixed(player_actor);
                    half = sum >> 1;
                    field_800C11A0 = g_player_controller->floor_y;
                    ARG(0) = 0;
                    g_current_controller->args[7] = half + (sum >> 2);
                    g_current_controller->args[6] = player_actor->x - 0x1400;
                    controller_clone_alloc(0x15, func_8005DF48);
                    g_current_controller->args[6] = player_actor->x + 0x1400;
                    controller_clone_alloc(0x15, func_8005DF48);
                    g_current_controller->args[7] -= half;
                    g_current_controller->args[6] = player_actor->x - 0x1400;
                    controller_clone_alloc(0x15, func_8005E7F4);
                    g_current_controller->args[6] = player_actor->x + 0x1400;
                    controller_clone_alloc(0x15, func_8005E7F4);
                    g_current_controller->args[6] = player_actor->x;
                    g_current_controller->args[7] = actor_top_fixed(player_actor);
                    controller_clone_alloc(0x15, func_8005E530);
                    hits++;
                    g_player_controller->args[6] = top;
                    g_player_controller->args[7] = id;
                    install_action(g_player_controller, player_crushed_action);
                    pad_schedule_pulses(0x19, 0x3C, 0xF, 3, 0, 6, 5, 6);
                } else if (!grabbed) {
                    controller_apply_damage(g_player_controller, &damage);
                    grabbed = 1;
                    PUSH_BACK(g_player_controller);
                }
            }
            controller_wait(1);
            step += 0x10;
        } while (REC.field30 < top);
        pad_schedule_pulses(5, 0x3C, 6, 3, 0, 6, 5, 2);
        temple_launch_five_effects(id);
        g_current_controller->actor = (Actor *)1;
        g_current_controller->args[6] = 1;
        gameplay_sfx_wrapper(0x16, 0, sfx_pan_at_world_x(REC.field2C));
        controller_clone_alloc(0x15, camera_shake_unit_amplitude);
        REC.field30 = top;
        TRIG.y = ty;
        if (hits) {
            controller_wait(0xD2);
            continue_panel_run();
            controller_wait(2);
        }
        controller_wait((u16)delay);
        gameplay_sfx_wrapper(0x15, 0, sfx_pan_at_world_x(REC.field2C));
        do {
            controller_wait(1);
            d = 0xFF;
            if (REC.field30 <= (player_actor->y >> 8)) {
                if ((player_actor->x >> 8) < REC.field2C)
                    d = REC.field2C - (actor_right_fixed(player_actor) >> 8);
                else
                    d = (actor_left_fixed(player_actor) >> 8) - REC.field2C;
            }
        } while (d < 100);
        while (REC.field30 >= top - depth) {
            REC.field30 -= 8;
            TRIG.y -= 8;
            controller_wait(2);
        }
        REC.field30 = top - depth;
        TRIG.y = ty - depth;
        controller_wait(2);
    }
}
