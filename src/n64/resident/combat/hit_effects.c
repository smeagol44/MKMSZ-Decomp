/* Blood, dust, debris and other effects of a hit. */
#include "action_calls.h"
#include "effect_spawn.h"
#include "actors.h"
#include "target_access.h"
#include "scene_trigger.h"

extern byte field_802C1B64;
extern void texture_release(int);
extern void controller_exit_current(void);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern void actor_setup_0(u16 id, short mode);
extern int random_uniform(int);
extern int palette_acquire(byte *, short, short);
extern int texture_acquire(short, short);
extern byte *debris_effect_file;
extern void actor_advance_vertical_phase(void);
extern int random_spread(int limit);
extern void controller_swap(Controller *a, Controller *b);
extern void effect_create_actor(int, byte *, int, int, int, int);
extern byte field_800B12DC[];
extern void effect_blood_unlimited(void);
typedef struct { byte pad[0x44]; int frame_index; } Record44;
extern Record44 *prison_bridge_boss_pose;
extern void actor_list_insert(Actor *, Actor **);
extern Actor *actor_from_selector(u32 *entry, int arg, byte *base, int flags);
extern byte *animation_select_stream(u16, short);
extern void animation_play_phase(u16);
#define G g_current_controller
extern void hit_blood_start(void);
extern void blood_fall_process(void);
extern Controller *controller_clone_alloc(int, Process);
extern void effect_play_at_copied_position(void);
extern int view_scale;
extern int backdrop_hidden;
extern int gameplay_hold;
extern int stage_max_x;
extern int stage_min_x;
extern void controller_remove_masked(u16, u16);
extern int controller_opponent_side(Controller *);
extern void run_scattered_particle(void);
typedef struct { short x, y, z, pad; short s, t; byte r, g, b, a; } Vertex;
typedef struct {
    void *next;
    int tiles;
    Vertex v[4];
    short kind, texture, palette, combine;
    int mode;
} Prim;
extern Prim *draw_peek_node(void);
extern void draw_submit_by_texture(int);
extern void controller_wait(int ticks);
extern int view_focal_length;
#define VERTEX(n, vx, vy)          \
    p->v[n].x = vx;                \
    p->v[n].y = vy;                \
    p->v[n].z = z;                 \
    p->v[n].s = 0;                 \
    p->v[n].t = 0;                 \
    p->v[n].r = color[n][0];       \
    p->v[n].g = color[n][1];       \
    p->v[n].b = color[n][2];       \
    p->v[n].a = 0x80
extern int field_800A1610;
extern int front_layer;
extern byte *player_package;
extern byte field_800B194C[];
extern byte field_800B1990[];
extern void palette_release(short);
#define OWN TARGET_RECORD(Actor, g_current_controller->actor)

/* The target is captured once. Each pass samples X before waiting.
 * This follows the physical slot even if its occupant changes. */
void track_actor_x_window(void)
{
    Controller *c = g_current_controller;
    int count = c->arg0;
    Actor *target = (Actor *)c->arg1;
    int lo = c->args[0];
    int hi = c->args[1];
    int saved_scale = view_scale;
    int saved = backdrop_hidden;
    int v;
    controller_remove_masked(0x1E, 0xFFFF);
    trigger_window.fade = 0;
    trigger_window.fade_step = 0x80;
    do {
        trigger_window.x_mode = 1;
        trigger_window.y_mode = 1;
        backdrop_hidden = 0;
        gameplay_hold = 1;
        v = target->x;
        if (v < lo) v = lo;
        else if (v > hi) v = hi;
        trigger_window.min_x = trigger_window.max_x = v;
        stage_max_x = v;
        stage_min_x = v;
        controller_wait(2);
    } while (count-- > 0);
    backdrop_hidden = saved;
    trigger_window.x_mode = 0;
    trigger_window.y_mode = 0;
    gameplay_hold = 0;
    view_scale = saved_scale;
    controller_exit_current();
}

void enemy_rising_strike_splash(void)
{
    u32 saved = G->args[4];
    int id;
    id = texture_acquire(0x40, 0x46);
    if (id > 0) {
        G->arg0 = G->actor->x;
        G->arg1 = (void *)(G->actor->y - 0x5000);
        G->args[0] = G->actor->z;
        G->args[1] = 16;
        G->args[2] = 6;
        G->args[3] = 1;
        G->args[4] = id;
        controller_clone_alloc(0x100, effect_play_at_copied_position);
        G->args[1] = 0;
        controller_clone_alloc(0x100, effect_play_at_copied_position);
    }
    id = texture_acquire(0x44, 0x40);
    if (id > 0) {
        G->arg0 = G->actor->x;
        G->arg1 = (void *)(G->actor->y - 0x9600);
        G->args[0] = G->actor->z;
        G->args[1] = 16;
        G->args[2] = 5;
        G->args[3] = 1;
        G->args[4] = id;
        controller_clone_alloc(0x100, effect_play_at_copied_position);
    }
    id = texture_acquire(0x40, 0x40);
    if (id > 0) {
        saved = G->args[4];
        G->arg0 = G->actor->x;
        G->arg1 = (void *)(G->actor->y - 0x8200);
        G->args[0] = G->actor->z;
        G->args[1] = 16;
        G->args[2] = 2;
        G->args[3] = 1;
        G->args[4] = id;
        controller_clone_alloc(0x100, effect_play_at_copied_position);
        G->args[1] = 0;
        controller_clone_alloc(0x100, effect_play_at_copied_position);
    }
    G->args[4] = saved;
}

/* Unlike emit_particles_at_owner, the emitter captures the starting
 * position once. Each particle still inherits +6E0 and reads the old
 * actor slot's render bit before allocating its own actor. */
void emit_particles_at_snapshot(void)
{
    Actor *a = g_current_controller->field684->actor;
    int x = a->x;
    int y = a->y + g_current_controller->field688;
    int z = a->z;
    u32 i;
    for (i = 0; i < g_current_controller->field680; i++) {
        Controller *child = controller_clone_alloc(0x28, run_scattered_particle);
        if (child) {
            child->arg0 = x;
            child->arg1 = (struct Pickup *)y;
            child->args[0] = z;
        }
        controller_wait(9);
    }
    controller_exit_current();
}

void enemy_pulse_inward_process(void)
{
    int texture;
    spawn_effect_from_actor(g_current_controller->actor->kind, 12, 0x6c, 20, 90, &texture, 0x4ebd0);
    if (g_current_controller->actor->render & 0x10) {
        g_current_controller->actor->x -= 0xd200;
        player_set_horizontal_velocity((byte *)g_current_controller->actor, 0x78000);
    } else {
        g_current_controller->actor->x += 0xd200;
        player_set_horizontal_velocity((byte *)g_current_controller->actor, -0x78000);
    }
    g_current_controller->actor->y += 0x3700;
    actor_setup_0(3, 0x4d);
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}

void enemy_pulse_outward_process(void)
{
    int texture;
    Controller *c;
    spawn_effect_from_actor(g_current_controller->actor->kind, 12, 108, 20, 90, &texture, 0x4EBD0);
    c = g_current_controller;
    if (c->actor->render & 0x10) {
        c->actor->x -= 0x6400;
        player_set_horizontal_velocity((byte *)c->actor, -0x38000);
    } else {
        c->actor->x += 0x6400;
        player_set_horizontal_velocity((byte *)c->actor, 0x38000);
    }
    g_current_controller->actor->y += 0x3700;
    animation_select_stream(1, 12);
    animation_play_phase(3);
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}

void blood_burst_from_back(void)
{
    Actor *actor = g_current_controller->actor;
    short count = g_current_controller->arg0;
    short delay = (int)g_current_controller->arg1;
    while (count > 0) {
        g_current_controller->stream = (byte *)(actor->render & 0x10 ? 0x4000 : 0x8000);
        g_current_controller->args[6] = actor->x + (actor->render & 0x10 ? -0xA00 : 0xA00);
        g_current_controller->args[7] = actor->y;
        g_current_controller->arg0 = actor->z;
        g_current_controller->arg1 = (struct Pickup *)(random_uniform(7) << 16);
        g_current_controller->args[0] = random_spread(5) << 16;
        controller_clone_alloc(0x15, effect_blood_unlimited);
        if (delay) {
            if (prison_bridge_boss_pose->frame_index == 0x13)
                break;
            if (g_player_controller->action == 0x502)
                break;
            count++;
            controller_wait((u16)delay);
        }
        count--;
    }
    controller_exit_current();
}

void hit_spawn_blood(void)
{
    if (g_current_controller->actor->kind == 11) {
        g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y + 0x1900;
        g_current_controller->arg0 = g_current_controller->actor->z;
        controller_clone_alloc(0x15, blood_fall_process);
    } else if (g_current_controller->actor->kind != 12) {
        g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y;
        g_current_controller->arg0 = g_current_controller->actor->z;
        controller_clone_alloc(0x15, hit_blood_start);
    }
}

void debris_tick_airborne(void)
{
    Actor *actor;
    int remaining;

    remaining = g_current_controller->field69C - 1;
    g_current_controller->field69C = remaining;
    if ((remaining <= 0) || (field_802C1B64 != 0)) {
        g_current_controller->floor_y = 0x81000000;
    }
    actor = g_current_controller->actor;
    actor->velocity_y += actor->acceleration_y * 2;
}

void hit_blood_process(void)
{
    byte gap[16]; /* Unidentified stack interval below the saved registers. */
    Actor *source = g_current_controller->actor;
    /* +6E4 starts as a direction or velocity, then becomes the stream. */
    int direction = (int)g_current_controller->stream;
    byte *colors;
    u32 selector;
    int palette, texture;

    if (source && (source->kind == 0xE ||
        (source->kind >= 0x14 && source->kind <= 0x18) ||
        source->kind == 0xF))
        colors = field_800B1990;
    else
        colors = field_800B194C;
    palette = palette_acquire(colors + 4, 0x100, 0);
    if (palette < 0)
        controller_exit_current();
    texture = texture_acquire(0x2E, 0x46);
    if (texture < 0) {
        palette_release(palette);
        controller_exit_current();
    }

    field_800A1610++;
    selector = (u32)(player_package + 0xF8C);
    if (actor_from_selector((u32 *)selector, 0, player_package, 1)) {
        g_current_controller->actor->texture_copy = texture;
        g_current_controller->actor->x = g_current_controller->args[6];
        g_current_controller->actor->y = g_current_controller->args[7] + 0x1000;
        g_current_controller->actor->z = g_current_controller->arg0;
        g_current_controller->actor->velocity_x = 0u - (u32)g_current_controller->arg1;
        g_current_controller->actor->render = 0x1040;
        if (direction == 0x4000) {
            g_current_controller->actor->velocity_x = (u32)g_current_controller->arg1;
            g_current_controller->actor->render |= 0x10;
        } else if (direction != 0x8000) {
            g_current_controller->actor->velocity_x = direction;
            g_current_controller->actor->render |= direction < 0 ? 0 : 0x10;
        }
        g_current_controller->actor->velocity_y = g_current_controller->args[0];
        g_current_controller->floor_y = 0xE000;
        g_current_controller->actor->flags = 2;
        g_current_controller->actor->layer = front_layer - 1;
        g_current_controller->actor->palette = palette - 0x80;
        g_current_controller->actor->body_height = 0x6C;
        /* The selector word is a byte offset in the package. */
        selector = *(u32 *)selector;
        g_current_controller->stream = player_package + selector;
        actor_list_insert(g_current_controller->actor, &active_actors);
        while ((animation_advance((byte *)g_current_controller->actor) & 3) != 2)
            controller_wait(2);
        actor_list_remove(g_current_controller->actor, &active_actors);
    }
    controller_wait(2);
    texture_release(texture);
    palette_release(palette);
    field_800A1610--;
    controller_exit_current();
}

void blood_start_for_victim(void)
{
    Controller *c = g_current_controller;
    if (c->actor->kind != 0xB) {
        controller_clone_alloc(0x15, hit_blood_start);
    } else {
        c->args[7] += 0x1800;
        controller_clone_alloc(0x15, blood_fall_process);
    }
}

/* The one-actor form of 8005FB60. The package actor is not checked. See
 * docs/campaigns/omega/15/omega15-shared.md. */
void blood_fall_process(void)
{
    byte *base;
    int side, palette, texture;
    byte unused[16];
    u16 render;

    if (field_800A1610 >= 5)
        controller_exit_current();
    side = (int)g_current_controller->stream;
    {
        register int colors __asm__("$4") = 0x8738;
        palette = palette_acquire(debris_effect_file + colors, 0x100, 0);
    }
    if (palette < 0)
        controller_exit_current();
    texture = texture_acquire(0x4C, 0x40);
    if (texture < 0) {
        palette_release(palette);
        controller_exit_current();
    }
    base = debris_effect_file;
    field_800A1610++;
    actor_from_selector((u32 *)base, 0, base, 1);
    OWN->texture_copy = texture;
    OWN->y = g_current_controller->args[7];
    OWN->x = g_current_controller->args[6];
    OWN->z = g_current_controller->arg0;
    OWN->velocity_x = -0x40000;
    OWN->render = 0x1040;
    if (side == 0x4000) {
        OWN->x = g_current_controller->args[6];
        OWN->velocity_x = 0x40000;
        OWN->render |= 0x10;
    } else if (side != 0x8000) {
        OWN->velocity_x = side;
        render = OWN->render;
        if (side >= 0)
            render |= 0x10;
        OWN->render = render;
    }
    OWN->velocity_y = -0x1000;
    g_current_controller->floor_y = 0xE000;
    OWN->flags = 0x2002;
    OWN->layer = front_layer - 1;
    OWN->palette = palette - 128;
    OWN->body_height = 0x6C;
    base = (byte *)*(int *)base;
    g_current_controller->stream = debris_effect_file + (int)base;
    actor_list_insert(g_current_controller->actor, &active_actors);
    while ((animation_advance((byte *)g_current_controller->actor) & 3) != 2)
        controller_wait(2);
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release(texture);
    palette_release(palette);
    field_800A1610--;
    controller_exit_current();
}

void effect_play_over_player(void)
{
    int palette;
    {
        register int k __asm__("$4") = 0x8738;
        palette = palette_acquire(debris_effect_file + k, 0x100, 0);
    }
    G->arg0 = G->actor->x;
    G->arg1 = (struct Pickup *)G->actor->y;
    G->args[0] = G->actor->z;
    actor_from_selector((u32 *)(debris_effect_file + G->args[2] * 4), 0, debris_effect_file, 1);
    G->actor->texture_copy = G->args[4];
    G->actor->x = g_player_controller->actor->x;
    G->actor->y = (int)G->arg1 + 0x6E00;
    G->actor->z = g_player_controller->actor->z - 0x100;
    G->floor_y = 0;
    G->actor->path_id = 0;
    G->actor->velocity_x = 0;
    G->actor->velocity_y = 0;
    G->actor->render = G->args[1] | 0x1040;
    G->actor->flags = 2;
    G->actor->body_height = 0x32;
    G->actor->palette = palette - 0x80;
    G->actor->acceleration_y = 0x7851;
    G->actor->flags |= 0x2000;
    actor_list_insert(G->actor, &active_actors);
    animation_select_stream(0, G->args[2]);
    animation_play_phase(G->args[3]);
    texture_release(G->args[4]);
    actor_list_remove(G->actor, &active_actors);
    controller_exit_current();
}

void effect_drop_debris(void)
{
    register u32 offset __asm__("$4") = 0x8738;
    int palette = palette_acquire(debris_effect_file + offset, 0x100, 0);
    int texture = texture_acquire(0x14, 0x14);
    byte *base;
    if (texture < 0) controller_exit_current();
    base = debris_effect_file;
    actor_from_selector((u32 *)(base + 0x20), 0, base, 1);
    g_current_controller->actor->texture_copy = texture;
    g_current_controller->actor->x = g_current_controller->arg0;
    g_current_controller->actor->y = (int)g_current_controller->arg1;
    g_current_controller->actor->z = g_current_controller->args[0];
    g_current_controller->floor_y = g_player_controller->floor_y + ((random_uniform(20) << 8) - 0xA00);
    g_current_controller->actor->path_id = 0;
    g_current_controller->actor->render = 0x1040;
    g_current_controller->actor->flags = 2;
    g_current_controller->actor->body_height = 0;
    g_current_controller->actor->palette = palette - 0x80;
    g_current_controller->actor->acceleration_y = 0x7851;
    g_current_controller->actor->flags |= 0x2000;
    g_current_controller->actor->base = base;
    actor_list_insert(g_current_controller->actor, &active_actors);
    animation_select_stream(0, 8);
    g_current_controller->args[4] = (u32)actor_advance_vertical_phase;
    actor_run_airborne_motion(g_current_controller->actor, g_current_controller->args[2], g_current_controller->args[1], 0x7851, 4, -1);
    animation_select_stream(0, 10);
    animation_play_phase(4);
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}

void screen_flash_process(void)
{
    byte color[4][4];
    Prim *p;
    int z;
    int i;
    int r, g, b, step;

    step = 0x20;
    b = g = r = 0x80;
    for (i = 0; i < 7; i++) {
        z = view_focal_length;
        p = draw_peek_node();
        p->kind = 1;
        p->combine = 2;
        p->tiles = 0;
        p->mode = 0xC084000;
        color[0][0] = color[1][0] = color[2][0] = color[3][0] = r;
        color[0][1] = color[1][1] = color[2][1] = color[3][1] = g;
        color[0][2] = color[1][2] = color[2][2] = color[3][2] = b;
        VERTEX(0, -0xA0, -0x78);
        VERTEX(1, 0xA0, -0x78);
        VERTEX(2, 0xA0, 0x78);
        VERTEX(3, -0xA0, 0x78);
        draw_submit_by_texture(0);
        controller_wait(1);
        r -= step;
        g -= step;
        b -= step;
    }
    controller_exit_current();
}

void spawn_throw_dust_wide(void)
{
    int dir;
    int x;
    int i;
    dir = (player_actor->render & 0x10) ? 1 : -1;
    g_current_controller->actor = 0;
    effect_create_actor(3, field_800B12DC, player_actor->x + dir * 0x4600 + (random_spread(0xF) << 8), player_actor->y + (random_spread(0xF) << 8), 0, 0x30);
    g_current_controller->args[6] = (u32)g_current_controller->next;
    for (i = 0; i <= 0x7800; i += 0x3C00) {
        effect_create_actor(3, field_800B12DC, player_actor->x - i * dir + (random_spread(0xF) << 8), player_actor->y + (random_spread(0xF) << 8), 0, 0);
    }
    controller_swap((Controller *)g_current_controller->args[6], g_current_controller->next);
    controller_exit_current();
}

void spawn_knockdown_dust(void)
{
    int dir;
    int x;
    int i;
    dir = (player_actor->render & 0x10) ? 1 : -1;
    g_current_controller->actor = 0;
    effect_create_actor(3, field_800B12DC, player_actor->x + dir * 0x4600 + (random_spread(0xA) << 8), player_actor->y + (random_spread(0xA) << 8), 0, 0x30);
    g_current_controller->args[6] = (u32)g_current_controller->next;
    for (i = -0x1E00; i <= 0x9600; i += 0x2800) {
        effect_create_actor(3, field_800B12DC, player_actor->x - i * dir + (random_spread(0xA) << 8), player_actor->y + (random_spread(0xA) << 8), 0, 0);
    }
    controller_swap((Controller *)g_current_controller->args[6], g_current_controller->next);
    controller_exit_current();
}
