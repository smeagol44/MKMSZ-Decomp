#include "action_calls.h"
#include "pad_pulse.h"
#include "target_access.h"
#include "scene_geometry.h"

extern SceneObject *prison_bridge_boss_pose;
extern Actor *encounter_actor;
extern byte field_800B9BB0, field_800C2402;
extern int stage_id;
extern byte *field_802E6E50, *field_801114F0, *pickup_resources;
extern void effect_create_actor(int, byte *, int, int, int, int);
extern int random_spread(int);
extern signed char sfx_pan_at_fixed_x(int);
extern void camera_shake_single_tick(void);

#define SCALED(word) ((u32)((int)((u32)(word) * 0x70) >> 8) << 8)
#define MIRRORED() (encounter_actor->render & 0x10)
#define SELF g_current_controller

static __inline__ int anchor_x(void)
{
    u32 offset = SCALED(prison_bridge_boss_pose[9].t.x);
    u32 x = encounter_actor->x;

    if (!MIRRORED())
        return x - offset;
    return offset + x;
}

#define ANCHOR_Y (SCALED(prison_bridge_boss_pose[9].t.y) + encounter_actor->y + 0x1200)

/* The Bridge attack at 8006EB8C uses this same object-nine anchor.
 * Keep the two palette temporaries distinct and finish X before GCC
 * reloads the objects for Y. The empty constraints emit no code. */
void bridge_emit_attack_effects(void)
{
    byte *saved;
    int shift;
    byte *palette, *attack_palette;
    u32 position;

    if (!(field_800B9BB0 & 1)) {
        shift = MIRRORED() ? -0x8A00 : 0x8A00;
        saved = pickup_resources;
        SELF->actor = 0;
        pickup_resources = field_802E6E50;
        attack_palette = pickup_resources + 0x46B8;
        position = (u32)anchor_x() + shift;
        __asm__("" : : "r"(position) : "memory");
        effect_create_actor(16, attack_palette, position, ANCHOR_Y, 0, 0);
        pickup_resources = saved;
    }
    /* On odd entries there was no intervening call or yield, so a
     * multiple of four here implies that shift was initialized above. */
    if (!(field_800B9BB0++ & 3)) {
        SELF->actor = 0;
        palette = pickup_resources + 0x42D0;
        position = (u32)anchor_x() + shift;
        __asm__("" : : "r"(position) : "memory");
        effect_create_actor(3, palette, position, ANCHOR_Y, 0, 0);
        /* Unlike Bridge 802F0D08, attempt both velocity stores even if
         * the result slot was cleared by the constructor. */
        TARGET_AT(u32, SELF->actor, 0x14) = random_spread(0x12000);
        TARGET_AT(u32, SELF->actor, 0x18) = -0x22000;
    }
    controller_exit_current();
}

typedef struct { short x, y; u16 ticks; } BurstOffset;
typedef char check_burst_offset[sizeof(BurstOffset) == 6 ? 1 : -1];

#define ROW rows[field_800C2402 - 1]

static __inline__ int row_x(short distance)
{
    u32 offset = (u32)distance << 8;
    u32 x = encounter_actor->x;

    if (!MIRRORED())
        return x - offset;
    return x + offset;
}

static __inline__ void emit_row(BurstOffset *rows, byte *source, int palette_offset)
{
    byte *palette;

    SELF->actor = 0;
    pickup_resources = source;
    palette = pickup_resources + palette_offset;
    effect_create_actor(14, palette, row_x(ROW.x),
                        encounter_actor->y + ((u32)ROW.y << 8), 0, 0x30);
    /* Unchecked read/modify/write, followed by an X read for pan. */
    TARGET_AT(u16, SELF->actor, 0x8C) &= ~0x1000;
}

#define PAN() sfx_pan_at_fixed_x(TARGET_AT(int, SELF->actor, 0x2C))

/* The exit controller supplies 12 rows for Prison and Bridge, 13
 * for Earth. Only the Prison and Bridge parent polls this count. */
void run_encounter_effect_sequence(void)
{
    BurstOffset *rows = (BurstOffset *)SELF->arg0;
    byte *saved;

    pad_schedule_pulses(5, 60, 6, 3, 0, 6, 5, 2);
    while (field_800C2402) {
        saved = pickup_resources;
        if ((stage_id == 4) | (stage_id == 8)) {
            emit_row(rows, field_802E6E50, 0x46DC);
            gameplay_sfx_wrapper(0x228, 0, PAN());
        } else {
            emit_row(rows, field_801114F0, 0x41FC);
            gameplay_sfx_wrapper(0xDB, 0, PAN());
            if (field_800C2402 == 3)
                gameplay_sfx_wrapper(0xDC, 0, 63);
        }
        pickup_resources = saved;
        SELF->args[6] = 1;
        SELF->args[7] = 1;
        controller_clone_alloc(0x15, camera_shake_single_tick);
        controller_wait(ROW.ticks);
        field_800C2402--;
    }
    controller_exit_current();
}
