/* Earth: flying monk encounter. */
#include "actors.h"
#include "stage_sound.h"
#include "earth_monk.h"
#include "triples.h"
#include "resource_calls.h"
#include "scene_trigger.h"

extern void model_run_xy_quads(void);
extern int D_802909E8;
extern int D_802C0FF4;
extern int D_800C244C;
extern int D_802E8224;
extern void controller_exit_current(void);
extern void controller_wait(int ticks);
extern signed char sfx_pan_from_view(void);
extern int wess_tag_status(int);
extern void wess_queue_tag_update(int value, void *record);
typedef struct {
    int field0;
    byte field4, field5;
    byte pad6[0x12];
} Record;
#define SIGN(x) ((x) > 0 ? 1 : ((x) < 0 ? -1 : 0))
extern u32 arena_bump_alloc(u32);
extern void arena_rewind(u32);
extern void controller_remove_masked(u16, u16);
extern short earth_802F5E22;
extern short loading_text_active;
extern short field_802F5C2C[];
extern int gameplay_hold;
extern byte *field_801AE470;
extern u32 flying_monk_file;
extern byte field_802F5E20[];
extern void draw_load_wait_text(void);
extern void run_particle_emitter(void);
extern int raw_file_load(int, void *);
extern Trigger *scene_trigger;
extern ParticleEmitter monk_emitter_1;
extern ParticleEmitter monk_emitter_2;
typedef struct {
    byte pad0[4];
    short *index;
    byte pad8[0x40];
} Record48;
typedef struct { u16 x, y, z; } Vertex;
extern Record48 *scene_objects;
extern Vertex **field_800BF28C;

void earth_check_flying_monk_contact(void)
{
    int player_dx, bottom_gap, x_margin;
    if (g_current_controller->health != MONK_FLIGHT_HEALTH) {
        MONK_START_REACTION(0);
        g_current_controller->health = MONK_FLIGHT_HEALTH;
        g_current_controller->args[4] = (u32)g_current_controller->next;
    }
    player_dx = player_actor->x - g_current_controller->actor->x;
    bottom_gap = (g_current_controller->args[0] << 8) - actor_bottom_fixed(player_actor);
    if (((player_dx < 0 ? -player_dx : player_dx) < 60000) && (u32)(bottom_gap + 70000) <= 80000) {
        if (g_player_controller->airborne_ticks) {
            if (actor_bottom_fixed(player_actor) > g_current_controller->actor->y + 0x1400 &&
                ((player_dx < 0 && actor_right_fixed(player_actor) > g_current_controller->actor->x - 0x2800) ||
                 (player_dx > 0 && actor_left_fixed(player_actor) < g_current_controller->actor->x + 0x2800))) {
                MONK_START_REACTION(1);
                g_current_controller->args[4] = (u32)g_current_controller->next;
            }
        } else if (((g_player_controller->action == 0x60B) | (g_player_controller->action == 0x107)) ||
                   g_player_controller->action == 0x10D ||
                   (g_player_controller->action == 0x210 && SIGN(player_dx) != SIGN((int)player_actor->velocity_x))) {
            x_margin = 0xA00;
            if (g_player_controller->action == 0x210) x_margin = 0x2800;
            if ((player_dx < 0 && g_current_controller->actor->x - x_margin < player_actor->x) ||
                (player_dx > 0 && player_actor->x < g_current_controller->actor->x + x_margin))
                goto hit;
        } else if ((player_dx < 0 && actor_right_fixed(player_actor) > g_current_controller->actor->x - 0x3200) ||
                   (player_dx > 0 && actor_left_fixed(player_actor) < g_current_controller->actor->x + 0x3200)) {
    hit:
            MONK_START_REACTION(1);
            g_current_controller->args[4] = (u32)g_current_controller->next;
        }
    }
}

void earth_track_monk_sound(void)
{
    Record rec;

    rec.field0 = 0;
    sfx_play_tagged(0xD8, 0x21, sfx_pan_from_view(), &rec);
    while (wess_tag_status(0x21) == 3) {
        rec.field5 = sfx_pan_from_view();
        wess_queue_tag_update(0x21, &rec);
        controller_wait(2);
    }
    controller_exit_current();
}

void earth_draw_monk_effect(void)
{
    Controller *c = g_current_controller;
    int y;

    c->arg0 = c->actor->x;
    y = c->actor->y;
    D_802909E8 = 0;
    D_802C0FF4 = -0x18;
    D_800C244C = 15;
    D_802E8224 = 10;
    c->args[4] = 0xFF;
    c->args[0] = 0;
    c->args[2] = 0;
    c->args[3] = 0;
    y -= 0x8000;
    c->arg1 = (struct Pickup *)y;
    model_run_xy_quads();
}

void earth_start_flying_monk_encounter(void)
{
    int id, i, step;
    short *index;

    /* The trigger word lies at +0x14 of the twelfth 0x3C-byte record. */
    controller_remove_masked(0x70, 0xFFFF);
    scene_trigger[11].active = 1;
    id = field_802F5C2C[0];
    index = scene_objects[id].index;
    field_800BF28C[id][*index].x = 0x2A;
    while ((int)player_actor->velocity_y < 0)
        controller_wait(2);
    index = scene_objects[id].index;
    step = 0x30;
    for (i = 0; i < 3; i++) {
        field_800BF28C[id][*index].x += step;
        controller_wait(2);
    }
    while (g_player_controller->action != 0x303) {
        if (!g_player_controller->health) {
            gameplay_hold = 0;
            controller_exit_current();
        }
        controller_wait(2);
    }
    if (!earth_802F5E22) {
        controller_clone_alloc(0x15, draw_load_wait_text);
        controller_wait(4);
        arena_rewind((u32)field_801AE470);
        flying_monk_file = arena_bump_alloc(file_unpacked_size(0x24));
        raw_file_load(0x24, (void *)flying_monk_file);
        monk_emitter_1.countdown = 0x7FF0FFFF;
        loading_text_active = 0;
        monk_emitter_1.threshold = 0;
        g_current_controller->arg0 = (int)&monk_emitter_1;
        controller_clone_alloc(0x15, run_particle_emitter);
        monk_emitter_2.countdown = 0x7FF0FFFF;
        monk_emitter_2.threshold = 0;
        g_current_controller->arg0 = (int)&monk_emitter_2;
        controller_clone_alloc(0x15, run_particle_emitter);
        /* +0x6F8 carries an argument word here, not a pickup pointer. */
        g_current_controller->arg0 = 1;
        g_current_controller->args[0] = -0x600;
        g_current_controller->arg1 = (struct Pickup *)0xFFFA991C;
        g_current_controller->args[1] = 0x6400;
        controller_clone_alloc(0x50, earth_run_flying_monk);
        *(short *)field_802F5E20 = 0;
        gameplay_hold = 0;
        while (controller_find_masked(0x50, 0xFFFF))
            controller_wait(2);
        controller_wait(180);
        controller_clone_alloc(0x15, draw_load_wait_text);
        controller_wait(4);
        arena_rewind(flying_monk_file);
        field_801AE470 = (byte *)arena_bump_alloc(file_unpacked_size(0x88));
        raw_file_load(0x88, field_801AE470);
        loading_text_active = 0;
        *(short *)field_802F5E20 = 1;
    }
    earth_802F5E22 = 1;
    controller_exit_current();
}
