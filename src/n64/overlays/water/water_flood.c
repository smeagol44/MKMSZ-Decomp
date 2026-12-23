#include "action_calls.h"
#include "event_region.h"
#include "trigger_switch.h"
#include "inventory_panel.h"
#include "upload_queue.h"
#include "scene_model.h"
#include "scene_block.h"
#include "sprite.h"
#include "triples.h"
#include "target_access.h"

extern void draw_prepend_node(int);
extern short g_stage_selector;
extern short saved_player_health;
extern short stage_reload_pending;
extern Trigger *scene_trigger;
extern byte *pickup_resources, input_map_empty[];
extern int palette_new(byte *, short, short);
extern Actor *actor_alloc(void);
extern void animation_start_primary(short);
extern int random_uniform(int), random_spread(int);
extern void sfx_play_panned(int, int, int), sfx_stop_descriptor(int);
extern signed char sfx_pan_at_fixed_x(int);
extern void transform_install_rotation(void *), transform_install_translation(void *);
extern Transform view_matrix;
extern void camera_shake_single_tick(void), effect_water_splash(void), reaction_lie_and_wait(void);
extern void continue_panel_run(void), water_spawn_splash_burst(void), pickup_presentation_spawn(void);
extern int field_802F2E90; /* set when the second key is used */
extern int field_802F2E74; /* 1 once the flood runs, 2 at the way out */
extern int field_802F2E7C, field_802F2E98; /* door movements */
extern RawCorner field_802F2DD0[4];
extern RawFace field_802F2DF0[2];
extern SceneExtra field_802F2E38[2];
extern ParticleEmitter field_802F2B3C;

#define SELF g_current_controller
#define GATE scene_trigger[15]
#define PANEL field_802F2DD0
#define FACE field_802F2DF0
#define TINT field_802F2E38
#define POSITIVE(v) ((v) & (~(v) >> 31))
#define OWN TARGET_RECORD(Actor, actor)

/* Chained stores run right to left. */
#define ALL_FOUR(rows, column, value) \
    ((rows)[0][column] = (rows)[1][column] = (rows)[2][column] = (rows)[3][column] = (value))
#define TINT_ALL(c) { \
    (c)[0][3] = 62; \
    (c)[3][0] = (c)[2][0] = (c)[1][0] = (c)[0][0] = 0; \
    (c)[3][1] = (c)[2][1] = (c)[1][1] = (c)[0][1] = 48; \
    (c)[3][2] = (c)[2][2] = (c)[1][2] = (c)[0][2] = 55; \
}
#define CORNER(face, n, px, from) { \
    FACE[face].corners[n].x = px; \
    FACE[face].corners[n].y = PANEL[from].y; \
    FACE[face].corners[n].z = PANEL[from].z; \
}
#define POINT(px, py) { point[0] = px; point[1] = py; point[2] = 0; }
#define LEFT (GATE.x - (GATE.width >> 1))
#define BURST(left, right, base, count, stream) { \
    SELF->arg0 = (left) << 8; \
    SELF->arg1 = (struct Pickup *)((right) << 8); \
    SELF->args[0] = ((base) + 48) << 8; \
    SELF->args[1] = ((base) + 60) << 8; \
    SELF->args[2] = 0; \
    SELF->args[3] = count; \
    SELF->args[4] = stream; \
    controller_clone_alloc(0x15, water_spawn_splash_burst); \
}

/* water_event.c raises 802F2E90 when the second key is used. The doors
 * close, the player is forced into a reaction after 70 passes, and the
 * script ends at trigger 75, once the player holds a rope. */
void water_run_flood(void)
{
    short point[4];
    RawFace faces[2]; /* never used, the static pair is */
    byte color[4][4];
    Sprite sprite;
    union { u32 word; short half[2]; } screen;
    int unused, clipped;
    int incoming;
    int palette, tick = 0, start_x, splashed = 0, drift = 0;
    int i, frame, step = 0, texture, depth, x, y, w, h;
    short top;
    Actor *actor;
    DrawNode *node;

    if (g_stage_selector >= 4) {
        scene_trigger[74].active = 0;
        scene_trigger[6].active = 0;
        controller_exit_current();
    }
    __asm__("" : "=r"(incoming));
    do {
        controller_wait(2);
    } while (!field_802F2E90);
    palette = palette_new(pickup_resources + 0x422C, 0x100, 0);

    PANEL[0].x = -GATE.width >> 1;
    PANEL[1].x = GATE.width >> 1;
    PANEL[2].x = -GATE.width >> 1;
    PANEL[3].x = GATE.width >> 1;
    PANEL[0].y = -GATE.height;
    PANEL[1].y = -GATE.height;
    PANEL[2].y = 0;
    PANEL[3].y = 0;
    PANEL[0].z = 0;
    PANEL[1].z = 0;
    PANEL[2].z = 0;
    PANEL[3].z = 0;

    w = (byte)textures[885].draw_w;
    h = (byte)textures[885].draw_h;
    w--;
    h--;
    start_x = GATE.x;

    CORNER(0, 0, PANEL[0].x, 0)
    CORNER(0, 1, PANEL[1].x, 1)
    CORNER(0, 2, PANEL[3].x, 3)
    CORNER(0, 3, PANEL[2].x, 2)
    FACE[0].corners[3].value = 5;
    FACE[0].uv2 = 0x505;
    FACE[0].uv3 = 0x500;
    TINT_ALL(TINT[0])
    FACE[0].corners[2].value = 0;
    FACE[0].corners[0].value = 128;
    FACE[0].corners[1].value = 128;

    CORNER(1, 0, PANEL[0].x - 320, 0)
    CORNER(1, 1, PANEL[0].x, 1)
    CORNER(1, 2, PANEL[0].x, 3)
    CORNER(1, 3, PANEL[0].x - 320, 2)
    TINT_ALL(TINT[1])
    FACE[1].corners[2].value = 0;
    FACE[1].corners[3].value = w;
    FACE[1].uv2 = w | h << 8;
    FACE[1].uv3 = h << 8;
    texture = 885;
    FACE[1].corners[0].value = texture;
    FACE[1].corners[1].value = palette - 128;

    actor = actor_alloc();
    OWN->bounds = &OWN->local;
    actor_list_insert(actor, &active_actors);
    SELF->actor = actor;
    /* Stock takes the word that s1 held on entry. The palette acquired
     * above goes to the second face and the sprite only. */
    OWN->palette = incoming - 128;
    OWN->render = 0x40;
    OWN->flags = 0x1022;
    OWN->base = pickup_resources;
    OWN->texture_copy = texture;
    OWN->texture = texture;
    animation_start_primary(2);
    do {
        controller_wait(2);
    } while (!field_802F2E90);
    SELF->args[6] = 20;
    SELF->args[7] = 1;
    controller_clone_alloc(0x15, camera_shake_single_tick);
    sfx_play_panned(236, 0, 127);
    field_802F2E74 |= 1;
    for (i = 0; i < 90; i++) {
        SELF->args[2] = 32;
        SELF->arg0 = (scene_objects[840].x - random_uniform(56)) << 8;
        SELF->arg1 = (struct Pickup *)((scene_objects[840].y - random_spread(150)) << 8);
        SELF->args[0] = 0;
        SELF->args[1] = 9;
        if (random_permille(750) == 0x8000) {
            sfx_play_panned(199, 0, sfx_pan_at_fixed_x(SELF->arg0));
            SELF->args[4] = 20;
        } else {
            sfx_play_panned(200, 0, sfx_pan_at_fixed_x(SELF->arg0));
            SELF->args[4] = 21;
        }
        controller_clone_alloc(0x15, effect_water_splash);
        if (i == 50)
            field_802F2E7C = 1;
        controller_wait(2);
    }
    field_802F2E98 = 1;
    controller_wait(2);
    field_802F2B3C.threshold = 7;
    field_802F2B3C.x = GATE.x;
    field_802F2B3C.y = GATE.y - 228;
    field_802F2B3C.z = 0;
    sfx_play_panned(234, 0, 63);
    frame = 0;
    do {
        frame++;
        if (frame == 70)
            actor_install_reaction((int)reaction_lie_and_wait, g_player_controller);
        if (frame == 80)
            sfx_play_panned(274, 0, 64);
        if (frame > 90) {
            actor_set_input_map(g_player_controller->actor, (int)input_map_empty);
            frame = -5000;
            special_lock = 1;
            controller_clone_alloc(0x15, continue_panel_run);
        }
        player_actor->render |= 0x800;
        depth = view_focal_length;
        node = (DrawNode *)draw_peek_node();
        node->kind = DRAW_UNTEXTURED_QUAD;
        node->tiles = 0;
        node->mode = 0x404240;
        node->combine = 2;
        ALL_FOUR(color, 0, 0);
        ALL_FOUR(color, 1, 48);
        ALL_FOUR(color, 2, 55);
        transform_install_translation(&view_matrix);
        transform_install_rotation(&view_matrix);
        POINT(LEFT, GATE.y - GATE.height)
        view_project_packed_point(point, &screen.word, &unused, &clipped);
        x = screen.half[1];
        if (x < 0)
            x = 0;
        node->vertices.fields[0].z = depth;
        node->vertices.fields[0].s = 0;
        node->vertices.fields[0].t = 0;
        top = screen.half[0];
        y = POSITIVE(top) - 120;
        node->vertices.fields[0].x = x - 160;
        node->vertices.fields[0].y = y;
        node->vertices.fields[0].r = color[0][0];
        node->vertices.fields[0].g = color[0][1];
        node->vertices.fields[0].b = color[0][2];
        node->vertices.fields[0].a = 0x80;
        PANEL_VERTEX(node, 1, 160, y, depth, color, 0x80);
        POINT(LEFT, GATE.y)
        view_project_packed_point(point, &screen.word, &unused, &clipped);
        top = screen.half[0];
        top = POSITIVE(top);
        y = top - 120;
        PANEL_VERTEX(node, 2, 160, y, depth, color, 0x80);
        PANEL_VERTEX(node, 3, x - 160, y, depth, color, 0x80);
        draw_prepend_node(2);

        if (GATE.x > start_x - 0x800) {
            transform_install_translation(&view_matrix);
            transform_install_rotation(&view_matrix);
            sprite.pos[1][0] = LEFT;
            sprite.pos[2][0] = LEFT;
            sprite.pos[0][1] = GATE.y - GATE.height;
            sprite.pos[1][1] = GATE.y - GATE.height;
            sprite.pos[0][0] = LEFT - 640;
            sprite.pos[3][0] = LEFT - 640;
            sprite.pos[2][1] = GATE.y;
            sprite.pos[3][1] = GATE.y;
            sprite.pos[0][2] = 0;
            sprite.pos[1][2] = 0;
            sprite.pos[2][2] = 0;
            sprite.pos[3][2] = 0;
            sprite.texture = step + 885;
            sprite.palette = palette - 128;
            sprite.flags = 0;
            sprite.actor_flags = 0;
            sprite.crop_width = 0;
            sprite.combine = 0;
            sprite.alpha = 192;
            ALL_FOUR(sprite.color, 0, 255);
            ALL_FOUR(sprite.color, 1, 255);
            ALL_FOUR(sprite.color, 2, 255);
            sprite.mode = 0x404240;
            POINT(LEFT, GATE.y - GATE.height)
            view_project_packed_point(point, &screen.word, &unused, &clipped);
            POINT(LEFT - 640, GATE.y)
            sprite.key = 2;
            draw_project_sprite_bands(&sprite);
            if (!(tick & 1)) {
                step++;
                if (step >= 5)
                    step = 0;
                animation_advance((byte *)actor);
                OWN->texture_copy = step + 885;
            }
            tick++;
        } else if (!splashed) {
            GATE.x += drift; /* never set, so always zero */
            splashed = 1;
            BURST(GATE.x, GATE.x - 4, GATE.y, 12, 20)
        }
        GATE.x -= 32;
        if (GATE.x < start_x - 2464)
            GATE.x += 32;
        controller_wait(2);
    } while (!(field_802F2E74 & 2));
    field_802F2B3C.countdown = 0;
    BURST(scene_blocks[56].x - 128, scene_blocks[56].x - 124, scene_blocks[56].y, 7, 20)
    controller_wait(2);
    BURST(scene_blocks[56].x - 128, scene_blocks[56].x - 124, scene_blocks[56].y, 3, 21)
    while (!g_player_controller->rope_attached)
        controller_wait(2);
    controller_wait(12);
    g_stage_selector = 4;
    saved_player_health = g_player_controller->health;
    stage_reload_pending = 1;
    controller_clone_alloc(0x15, pickup_presentation_spawn);
    sfx_stop_descriptor(234);
    sfx_stop_descriptor(236);
    controller_exit_current();
}
