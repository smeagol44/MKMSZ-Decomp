#include "draw_queue.h"
#include "scene_layers.h"
#include "stage_sound.h"

extern u32 draw_peek_node(void);
extern void draw_submit_by_texture(int key);
extern int view_focal_length;
extern int random_uniform(unsigned int n);
extern Actor *actor_alloc(void);
extern void controller_wait(int);
extern byte *field_80111EA8, *field_801AF418;
extern StageSound wind_sound_802F6990;
extern int field_800A16A0[4];

#define SAVE(n) { red = pieces[n].r; green = pieces[n].g; blue = pieces[n].b; }
#define RESTORE(n) { pieces[n].r = red; pieces[n].g = green; pieces[n].b = blue; }
#define FILL(n, value) { pieces[n].r = value; pieces[n].g = value; pieces[n].b = value; }
#define FADE(n, amount) { pieces[n].r -= amount; pieces[n].g -= amount; pieces[n].b -= amount; }
#define SOUND(event) sfx_play_tagged(event, 13, 0, &wind_sound_802F6990.trigger)
#define CORNER(n, xx, yy) { \
    p->vertices.fields[n].x = xx; \
    p->vertices.fields[n].y = yy; \
    p->vertices.fields[n].z = view_focal_length; \
    p->vertices.fields[n].s = 0; \
    p->vertices.fields[n].t = 0; \
    p->vertices.fields[n].r = white[0]; \
    p->vertices.fields[n].g = white[1]; \
    p->vertices.fields[n].b = white[2]; \
    p->vertices.fields[n].a = 255; \
}

void wind_flash_layer_pieces(void)
{
    byte white[3];
    Actor *a;
    LayerPiece *pieces;
    int i, slot, neighbor, red, green, blue, ticks, dx;
    DrawNode *p;

    /* Wind stage startup allocates two scene actors and the player
     * before this process. No actor allocation follows the first wait. */
    a = actor_alloc();
    a->render = 0x200;
    a->base = field_801AF418;
    actor_list_insert(a, &active_actors);
    pieces = (LayerPiece *)(field_80111EA8 + *(int *)a->base + sizeof(SceneLayer));
    for (;;) {
        /* Rolls 1 and 2 select the pair. On the other 1..5 rolls the
         * initial 3 survives. Keep the two comparisons separate for GCC. */
        ticks = random_uniform(16);
        if (ticks >= 6)
            slot = -1;
        else if (ticks == 1 || (slot = 3, ticks == 2))
            slot = 2;
        if (slot < 0) {
            /* Shift a single piece out and back on consecutive sound
             * events. A cycle ending on the outbound shift keeps it. */
            slot = (u32)random_uniform(10) < 6;
            SAVE(slot);
            controller_wait((u16)(random_uniform(2) * 64u));
            FILL(slot, 80);
            ticks = random_uniform(380) - 32;
            pieces[slot].x = ticks;
            ticks = random_uniform(32) + 56;
            pieces[slot].y = ticks;
            ticks = random_uniform(20) + 40;
            dx = 512;
            while (ticks--) {
                if ((u32)random_uniform(16) >= 15 || dx < 0) {
                    SOUND(100 | (random_uniform(15) & 1));
                    pieces[slot].x += dx;
                    dx = -dx;
                }
                FADE(slot, 1);
                controller_wait(2);
            }
            RESTORE(slot);
            pieces[slot].x += 512;
        } else if (slot == 3) {
            SAVE(slot);
            controller_wait((u16)(random_uniform(2) * 64u));
            ticks = random_uniform(380) - 32;
            pieces[slot].x = ticks;
            ticks = random_uniform(32) + 56;
            pieces[slot].y = ticks;
            ticks = random_uniform(8) + 10;
            /* A white quad, one bright piece and four dimmer neighbors.
             * Everyone gets the primary piece's original RGB at the end. */
            neighbor = field_800A16A0[0];
            pieces[neighbor].x = pieces[slot].x + 32;
            pieces[neighbor].y = pieces[slot].y + 32;
            neighbor = field_800A16A0[1];
            pieces[neighbor].x = pieces[slot].x;
            pieces[neighbor].y = pieces[slot].y - 32;
            neighbor = field_800A16A0[2];
            pieces[neighbor].x = pieces[slot].x + 96;
            pieces[neighbor].y = pieces[slot].y;
            neighbor = field_800A16A0[3];
            pieces[neighbor].x = pieces[slot].x + 72;
            pieces[neighbor].y = pieces[slot].y + 30;
            SOUND(99);
            p = (DrawNode *)draw_peek_node();
            p->kind = DRAW_UNTEXTURED_QUAD;
            p->mode = 0x0C084000;
            p->combine = 2;
            white[0] = white[1] = white[2] = 255;
            CORNER(0, -160, -120);
            CORNER(1, 160, -120);
            CORNER(2, 160, 120);
            CORNER(3, -160, 120);
            draw_submit_by_texture(0);
            controller_wait((u16)ticks);
            FILL(slot, 255);
            ticks = random_uniform(5) + 25;
            while (ticks--) {
                FADE(slot, 8);
                for (i = 0; i < 4; i++) {
                    neighbor = field_800A16A0[i];
                    FADE(neighbor, 2);
                }
                controller_wait(2);
            }
            pieces[slot].x += 512;
            for (i = 0; i < 4; i++) {
                neighbor = field_800A16A0[i];
                RESTORE(neighbor);
                pieces[neighbor].x += 512;
            }
            RESTORE(slot);
        } else {
            SAVE(slot);
            controller_wait((u16)(random_uniform(2) * 64u));
            ticks = random_uniform(380) - 32;
            pieces[slot].x = ticks;
            ticks = random_uniform(32) + 32;
            pieces[slot].y = ticks;
            ticks = random_uniform(8) + 10;
            /* The stock draw above gives 11..18. Preserve the test. */
            neighbor = ticks < 9;
            pieces[neighbor].x = pieces[slot].x - 32;
            pieces[neighbor].y = pieces[slot].y - 32;
            controller_wait((u16)ticks);
            SOUND(104);
            FILL(slot, 255);
            ticks = random_uniform(5) + 25;
            while (ticks--) {
                FADE(slot, 8);
                FADE(neighbor, 2);
                controller_wait(2);
            }
            pieces[slot].x += 512;
            RESTORE(neighbor);
            pieces[neighbor].x += 512;
            RESTORE(slot);
        }
    }
}
