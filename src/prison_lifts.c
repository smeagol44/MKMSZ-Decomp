#include "action_calls.h"
#include "stage_sound.h"
#include "trigger_switch.h"
#include "event_region.h"
#include "frame_camera.h"
#include "palette_slots.h"

extern int field_8009A8E4, field_802C0FF0;
extern short field_8009FBE8;
extern void func_80064DD0(int slot, int arg, int value, int level);
extern signed char func_800650EC(int x);
extern int palette_acquire(byte *source, short count, short mode);
extern byte *pickup_resources;
extern u32 stage_awards;
extern void wess_stop_tag(int tag);
extern short field_802C0D56;
extern Trigger *field_802E729C;

typedef struct { int selector, x, y, bit; } LiftSign;
typedef struct {
    int mesh, other, floor, wall, palette;
    LiftSign sign[3];
    int y[3];
    short field50, start;
    int speed;
} Lift;
/* The table begins at 802F26C8. Selectors 4..7 address two disjoint
 * arrays. GCC must materialize the base separately for each access
 * width. Sharing one symbol shortens the loop by eight bytes. */
typedef struct {
    byte prefix[8];
    short texture[4];
    Actor *owner[4];
} SignSlots;
typedef char check_slots[sizeof(SignSlots) == 0x20 ? 1 : -1];
extern SignSlots prison_lift_textures, prison_lift_owners;
typedef struct { u32 words[16]; } Presentation;
typedef char check_lift[sizeof(Lift) == 0x58 ? 1 : -1];

#define SIGN lift->sign[i]
#define TEX prison_lift_textures.texture[SIGN.selector - 4]
#define OWNER prison_lift_owners.owner[SIGN.selector - 4]
#define ACTOR g_current_controller->actor
#define COPY(a) (*(Presentation *)((byte *)(a) + 0x60))
#define MESH field_80111FF8[lift->mesh]
#define FLOOR field_800C2568[lift->floor]
#define WALL field_802E729C[lift->wall]
#define ABS(a) ((a) >= 0 ? (a) : -(a))
#define X (player_actor->x >> 8)
#define Y (player_actor->y >> 8)
#define OVER (X >= FLOOR.field0 + FLOOR.field10 && X <= FLOOR.field0 + FLOOR.field18)
#define PRESENT(j) (actors[j] && (short)actors[j]->palette == bright - 0x80)
#define PAD (*g_player_controller->input)
#define TARGET lift->y[next]

void prison_run_lift(void)
{
    Actor *actors[3];
    StageSound sound;
    Lift *lift = (Lift *)g_current_controller->arg0;
    int i, base, bright, step, distance;
    short current, next, mask;
    u32 *entry;
    byte *camera;

    /* The setup process passed one of five 0x58-byte rows. Every
     * actor allocation is within four ticks of our first dispatch. */
    WALL.height -= 8;
    base = palette_acquire(pickup_resources + lift->palette + 4, 256, 0);
    bright = palette_acquire(pickup_resources + 0x320, 256, 0);
    for (i = 0; i < 3; i++) {
        if (SIGN.selector == -1) {
            actors[i] = 0;
            continue;
        }
        entry = (u32 *)pickup_resources + SIGN.selector;
        {
            register u32 word __asm__("$4") = *entry;
            word = *(u32 *)(word + (u32)pickup_resources);
            actor_from_selector((u32 *)(word + (u32)pickup_resources), 0, pickup_resources, 1);
        }
        ACTOR->texture_copy = ABS(TEX);
        ACTOR->texture = ABS(TEX);
        {
            register int coordinate __asm__("$3") = MESH.x;
            ACTOR->x = (u32)(SIGN.x + coordinate) << 8;
            coordinate = MESH.y;
            ACTOR->y = (u32)(SIGN.y + coordinate) << 8;
        }
        ACTOR->z = 0;
        ACTOR->layer = field_802C0FF0 + 1;
        ACTOR->fieldD8 = 108;
        ACTOR->render = 0x40;
        ACTOR->flags = 2;
        ACTOR->palette = base - 0x80;
        entry = (u32 *)*entry;
        g_current_controller->stream = pickup_resources + (u32)entry;
        actor_list_insert(ACTOR, &active_actors);
        actors[i] = ACTOR;
        if (TEX >= 0) {
            animation_advance((byte *)ACTOR);
            {
                int id = TEX;
                TEX = -id;
            }
            OWNER = ACTOR;
        } else {
            controller_wait(2);
            /* A negative texture reuses a sign. Copy exactly the
             * 64-byte presentation slice, including embedded pointers.
             * See docs/omega11-lifts.md for the retained owner case. */
            g_current_controller->records = (struct Pickup *)OWNER;
            COPY(ACTOR) = COPY(g_current_controller->records);
        }
    }
    current = lift->start;
    controller_wait(120);
    /* Seeded from the low half of stage_awards. */
    mask = field_802C0D56;

    for (;;) {
        /* A pending stop is one-based until both input checks finish.
         * The second combination wins if both can be used. */
        next = 0;
        do {
            if (mask >> 1 != stage_awards) {
                mask = (stage_awards << 1) | 1;
                for (i = 0; i < 3; i++) {
                    if (SIGN.selector == -1) continue;
                    if (current == i) actors[i]->palette = base - 0x80;
                    else if (mask >> SIGN.bit & 1) actors[i]->palette = bright - 0x80;
                    else continue;
                    {
                        register Actor *a __asm__("$3") = actors[i];
                        a->field80 = field_80290A00[(short)a->palette].active;
                    }
                }
            }
            if (current > 0) {
                for (i = current - 1; i >= 0; i--) {
                    if (ABS(Y - lift->y[i]) < 2)
                        next = i + 1;
                }
            }
            controller_wait(2);
        } while (!next && !(Y == FLOOR.field4 && OVER));
        if (!next) {
            while (Y == FLOOR.field4 && OVER) {
                if ((PAD & 0x22) == 0x22 && current + 1 < 3 && PRESENT(current + 1)) next = current + 2;
                if ((PAD & 0x82) == 0x82 && current - 1 >= 0 && PRESENT(current - 1)) next = current;
                controller_wait(2);
                if (next) break;
            }
        }
        if (!next) continue;
        next--;
        step = 0;
        if (current < next) step = -lift->speed;
        if (next < current) step = lift->speed;
        gameplay_sfx_wrapper(0x12C, 0, func_800650EC(MESH.x));
        sound.params.kind = 0;
        /* Address the camera through max_y, also reading bias_y and height. */
        camera = (byte *)&field_80111DF0 + 0x30;
        func_80064EC8(0x12D, 20, func_800650EC(MESH.x), &sound.params);
        while ((step < 0 && FLOOR.field4 > TARGET) || (step > 0 && FLOOR.field4 < TARGET)) {
            if ((step < 0 && FLOOR.field4 + step < TARGET) ||
                (step > 0 && FLOOR.field4 + step > TARGET))
                step = TARGET - FLOOR.field4;
            distance = ABS(MESH.x - X) >> 3;
            if (distance >= 128) sound.params.field4 = 0;
            else sound.params.field4 = 127 - distance;
            sound.params.field5 = func_800650EC(MESH.x);
            wess_queue_tag_update(20, &sound);
            MESH.y += step;
            field_80111FF8[lift->other].y += step;
            FLOOR.field4 += step;
            WALL.y += step;
            if (!field_8009FBE8)
                *(int *)camera = ((u32)FLOOR.field4 << 8) - field_8009A8E4
                               - *(int *)(camera - 0x24) - ((u32)*(int *)(camera - 0x2C) << 7);
            for (i = 0; i < 3; i++)
                if (actors[i]) actors[i]->y += (u32)step << 8;
            controller_wait(2);
        }
        /* Keep the mask live through movement so GCC allocates s6
         * for it and s5 for the adjacent-stop test. */
        __asm__("" : : "r"(mask));
        wess_stop_tag(20);
        func_80064DD0(0x12E, 0, sound.params.field5, sound.params.field4);
        mask = 0;
        current = next;
    }
}
