#include "action_calls.h"
#include "event_region.h"
#include "trigger_switch.h"
#include "stage_sound.h"
#include "inventory_panel.h"
#include "matrix_ops.h"

extern void draw_prepend_node(int);
extern short field_8009FBE8;
extern int field_80111E1C, field_80111E20, field_80111E48;
extern int field_802F2E88, water_max_heights[3];
extern int func_800353D0(int, int, int);
extern void func_80064D78(int);
extern int func_80064E90(int);
extern int func_802F2818(Actor *, int *);
extern short g_stage_selector;
extern Trigger *scene_trigger, *field_802E729C;
extern void transform_install_rotation(void *), transform_install_translation(void *);
extern int wess_event_status(int);
extern Transform view_matrix;

/* The platform branch reads the signed horizontal offsets of a 0xB8
 * floor row and writes the position of a separate 0x3C collision box. */
typedef struct {
    int x, y, z;
    byte padC[4];
    short left;
    byte pad12[6];
    short right;
    byte pad1A[0x9E];
} WaterFloor;
typedef char check_water_floor[sizeof(WaterFloor) == sizeof(RecordB8) ? 1 : -1];

enum { LEVEL_LOWER = 0x2000, LEVEL_RAISE = 0x4000, LEVEL_DRAW = 0x8000 };

#define FLOOR(i) (((WaterFloor *)field_800C2568)[i])
#define FIRST field_80111FF8[water->field1C]
#define SECOND field_80111FF8[water->field20]
#define TOP (water->y - (u32)water->height)
#define ON_FLOOR(row) ((player_actor->y >> 8) == (row).y && \
    (player_actor->x >> 8) >= (int)((row).x + (u32)(row).left) && \
    (player_actor->x >> 8) <= (int)((row).x + (u32)(row).right))

/* Carry the player first, then test support again before updating the
 * vertical view bounds. Preserve the reload after the first bound store.
 * The three sets of argument writes have no intervening clone calls. */
#define PLATFORM(row, box, spread) { \
    u32 surface; \
    if (state > 0) { \
        (box).x = (row).x = FIRST.x; \
        if (ON_FLOOR(row)) \
            player_actor->x += (u32)dx << 8; \
    } \
    if (ON_FLOOR(row)) { \
        *(volatile int *)&field_80111E20 = ((u32)(row).y << 8) - 0x8000; \
        field_80111E1C = ((u32)(row).y << 8) - 0x8000; \
    } \
    surface = TOP; \
    (row).y = surface - 32; \
    (box).y = surface + 0x88; \
    if (!func_800353D0((row).x, (row).y, (row).z) && !(tick & 15)) { \
        Controller *c = g_current_controller; \
        c->args[2] = 0x20; \
        c->arg0 = (u32)(row).x << 8; \
        c->records = (struct Pickup *)(((u32)(row).y + 40) << 8); \
        c->args[0] = 0; \
        c->args[1] = 9; \
        c->args[4] = 20; \
        c->arg0 = ((u32)(row).x + (spread)) << 8; \
        c->records = (struct Pickup *)((u32)c->records - 0x1000); \
        c->args[1] = 9; \
        c->args[4] = 20; \
        c->arg0 = ((u32)(row).x - (spread)) << 8; \
        c->args[1] = 9; \
        c->args[4] = 20; \
    } \
}

void water_update_level_and_platforms(void)
{
    short point[4];
    StageSound sound;
    byte color[4][4];
    union { u32 word; short half[2]; } screen;
    int unused, clipped;
    EventRegion *region, *regions;
    u32 tick;
    int bottom, top, playing = 0;
    int id = g_current_controller->arg0;
    int state = 0, dx, dy;
    int volume;
    int depth, x, y, area, index;
    int distance;
    u32 frame_gap;
    int *flags;
    Controller *owner;
    Trigger *water;
    DrawNode *node;

    controller_wait(4);
    owner = g_current_controller;
    /* The 0xB8 frame carries the previous word at sp+5C and all 20 sound
     * bytes at sp+18. Keep the controller reload ahead of initialization.
     * frame_gap reserves an unused spill slot without a load or store. */
    __asm__ __volatile__("" : "=g"(tick), "=m"(sound), "=g"(frame_gap) : "r"(owner));
    regions = field_80111FF8;
    area = (u32)owner->records;
    flags = (int *)owner->args[1];
    index = owner->args[0];
    region = &regions[area];
    water = &scene_trigger[index];
    volume = 0;
    dy = 2;
    dx = 2;
    bottom = water->y - 32u;
    top = water->y - (u32)water_max_heights[id];

    /* State -1 marks the minimum, 1 the maximum and 0 a moving level.
     * Only mode two at selector three prepositions the first region. */
    if (g_stage_selector == 3) {
        switch (id) {
        case 0:
            dy = 4;
            state = 1;
            water->height = water_max_heights[0];
            break;
        case 1:
            dy = 4;
            state = -1;
            water->height = 32;
            break;
        case 2:
            dx = 0;
            state = 1;
            water->height = water_max_heights[2];
            FIRST.x = water->x - 402u;
            break;
        }
    } else if (g_stage_selector == 4 || g_stage_selector == 5) {
        field_802F2E88 = 1;
        switch (id) {
        case 0:
            state = -1;
            water->height = 32;
            dy = 4;
            break;
        case 1:
            dy = 4;
            state = 1;
            water->height = water_max_heights[1];
            break;
        case 2:
            state = -1;
            water->height = 32;
            break;
        }
    } else {
        switch (id) {
        case 0:
            dy = 4;
            state = 1;
            water->height = water_max_heights[0];
            break;
        case 1:
            dy = 4;
            state = -1;
            water->height = 32;
            break;
        case 2:
            state = -1;
            water->height = 32;
            break;
        }
    }

    for (;;) {
        if (state < 0)
            tick = 1;
        tick++;
        /* Event status 3 can bypass the constructor on the first update.
         * The tag queue still copies the entire message. */
        if ((((*flags & LEVEL_RAISE) != 0) | (state >= 0)) &&
            (volume = func_802F2818(player_actor, (int *)water)) > 0) {
            playing = 1;
            if (wess_event_status(0xA2) != 3)
                func_80064EC8(0xEE, id + 16, 64, &sound.params);
            sound.params.field4 = 127;
            wess_queue_tag_update(id + 16, &sound);
        } else if (playing) {
            sound.params.field4 = volume;
            wess_queue_tag_update(id + 16, &sound);
            volume = func_802F2818(player_actor, (int *)water);
            if ((volume <= 0) | (state < 0)) {
                playing = 0;
                func_80064D78(0xEE);
                if (state < 0)
                    func_80064D78(0xF2);
            }
        }
        if (*flags & LEVEL_RAISE) {
            if (func_80064E90(0xF2) != 3)
                func_80064EC8(0xF2, id + 16, 0, &sound.params);
            water->height += (u32)dy;
            state = 0;
            if ((int)TOP < top) {
                water->height -= (u32)dy;
                state = 1;
                *flags &= ~LEVEL_RAISE;
            }
        } else if (*flags & LEVEL_LOWER) {
            water->height -= (u32)dy;
            state = 0;
            if ((int)TOP > bottom) {
                water->height += (u32)dy;
                state = -1;
                *flags &= ~LEVEL_LOWER;
            }
        }

        if (state == -1)
            region->y = -0x1F400;
        else
            region->y = TOP;

        if (water->field1C) {
            if (state > 0) {
                FIRST.x += (u32)dx;
                /* The second platform stops beyond the left edge. Both
                 * reverse paths undo the overshoot and step inward. */
                if (water->field38 == -2) {
                    if (FIRST.x < (int)(water->x - 400u))
                        dx = 0;
                    if (FIRST.x > (int)(water->x + 400u)) {
                        dx = -dx;
                        FIRST.x += (u32)dx;
                        FIRST.x += (u32)dx;
                    }
                } else if (FIRST.x > (int)(water->x + 400u) || FIRST.x < (int)(water->x - 400u)) {
                    dx = -dx;
                    FIRST.x += (u32)dx;
                    FIRST.x += (u32)dx;
                }
            }
            FIRST.y = TOP - 32;
        }
        if (water->field20) {
            if (state > 0)
                SECOND.x = FIRST.x;
            SECOND.y = TOP - 32;
        }
        if (water->field38 == -1)
            PLATFORM(FLOOR(35), field_802E729C[69], 96);
        if (water->field38 == -2)
            PLATFORM(FLOOR(36), field_802E729C[70], 108);

        if (*flags & LEVEL_DRAW) {
            int pos;
            if (field_8009FBE8)
                pos = field_80111E48;
            else
                pos = player_actor->y;
            distance = (pos >> 8) - (u32)water->y;
            if (distance < 0)
                distance = water->y - (u32)(pos >> 8);
            distance = (int)(((u32)water->height - distance) << 8) / water->height;
            transform_install_translation(&view_matrix);
            transform_install_rotation(&view_matrix);
            point[0] = water->x - (u32)(water->width >> 1);
            point[1] = TOP;
            point[2] = water->z;
            view_project_packed_point(point, &screen.word, &unused, &clipped);
            if (!clipped) {
                int w, h;
                depth = field_800BF304;
                node = (DrawNode *)draw_peek_node();
                x = screen.half[1];
                if (x < 0)
                    x = 0;
                node->kind = DRAW_UNTEXTURED_QUAD;
                node->tiles = 0;
                node->mode = 0x404240;
                node->combine = 2;
                color[0][0] = color[1][0] = color[2][0] = color[3][0] = 0;
                color[0][1] = color[1][1] = color[2][1] = color[3][1] = 75 + ((int)(distance * 25u) >> 8);
                color[0][2] = color[1][2] = color[2][2] = color[3][2] = 87 + ((int)(distance * 29u) >> 8);
                /* X is the low half of packed Y:X. Keep the first S/T
                 * stores ahead of the Y load, then span to bottom right. */
                node->vertices.fields[0].s = 0;
                node->vertices.fields[0].t = 0;
                y = screen.half[0];
                if (y < 0)
                    y = 0;
                w = 320 - x;
                h = 240 - y;
                node->vertices.fields[0].x = x - 160;
                node->vertices.fields[0].y = y - 120;
                node->vertices.fields[0].z = depth;
                node->vertices.fields[0].r = color[0][0];
                node->vertices.fields[0].g = color[0][1];
                node->vertices.fields[0].b = color[0][2];
                node->vertices.fields[0].a = 0x80;
                PANEL_VERTEX(node, 1, x - 160 + w, y - 120, depth, color, 0x80);
                PANEL_VERTEX(node, 2, x - 160 + w, y - 120 + h, depth, color, 0x80);
                PANEL_VERTEX(node, 3, x - 160, y - 120 + h, depth, color, 0x80);
                draw_prepend_node(2);
            }
            *flags &= ~LEVEL_DRAW;
        }
        __asm__("" : : "g"(frame_gap));
        controller_wait(2);
    }
}
