#include "action_calls.h"
#include "damage.h"
#include "scene_trigger.h"
#include "water_patrol.h"

extern void animation_start_primary(short);
extern byte field_8009F988[];
extern int field_802C0FF0;
extern int random_uniform(unsigned int);
extern int trigger_contains_actor(Actor *, int *);
extern void reaction_water_hazard(void);
extern void sfx_play_panned(int, int, int);
extern signed char sfx_pan_at_fixed_x(int);
extern int palette_acquire(byte *, short, short);
extern byte *pickup_resources;
extern Trigger *scene_trigger;
extern void water_cycle_actor_palettes(void);

#define SELF (g_current_controller->actor)
#define COLOR SELF->channels
#define RESTORE_COLOR() {                                       \
    for (i = 0; i < 4; i++) {                                   \
        COLOR[0][i] = COLOR[1][i] = 0x20;                       \
        COLOR[2][i] = 0x40;                                     \
    }                                                           \
    COLOR[1][0] = -0x80;                                        \
}

void water_patrol_contact_hazard(void)
{
    WaterArgs *args = (WaterArgs *)g_current_controller;
    u16 damage;
    u32 phase, offset;
    int left, right, test;
    int id, palette, texture;
    byte *base;
    int player_delay = 0, other_delay = 0, duration = 0;
    int engaged = 0;
    int step;
    int i, sound;
    Controller *other;
    unsigned int contact;

    /* 8002E1FC can adjust damage in place. Do not reset it per hit. */
    damage = 0x20;
    id = args->trigger;
    test = args->animation_trigger;
    left = scene_trigger[id].x - (u32)args->range;
    right = scene_trigger[id].x + (u32)args->range;
    palette = palette_acquire(pickup_resources + 0x4270, 0x100, 0);
    if (palette < 0)
        controller_exit_current();
    texture = ((WaterArgs *)g_current_controller)->texture;
    base = pickup_resources;
    actor_from_selector((u32 *)(base + 0x58), 0, base, 1);
    if (!SELF)
        controller_exit_current();
    SELF->texture_copy = texture;
    SELF->x = (u32)scene_trigger[id].x << 8;
    SELF->y = (u32)scene_trigger[id].y << 8;
    SELF->z = 0;
    SELF->render = 0x40;
    SELF->flags = 0x2002;
    SELF->palette = palette - 0x80;
    SELF->body_height = 12;
    SELF->layer = field_802C0FF0;
    COLOR[0][0] = COLOR[0][1] = COLOR[0][2] = COLOR[0][3] = COLOR[1][1] = COLOR[1][2] = 0x20;
    COLOR[1][0] = -0x80;
    COLOR[2][0] = COLOR[2][1] = COLOR[2][2] = COLOR[2][3] = 0x40;
    offset = *(u32 *)(base + 0x58);
    g_current_controller->stream = pickup_resources + offset;
    actor_list_insert(SELF, &active_actors);
    animation_advance((byte *)SELF);
    controller_wait(1);

    /* The stock parity test consumes the existing word at sp+1C.
     * GCC spills this output there without emitting a write. */
    __asm__("" : "=g"(phase));
    step = 0x10;

    for (;;) {
        if (--player_delay < 0)
            player_delay = 0;
        if (--other_delay < 0)
            other_delay = 0;
        /* Player takes precedence. Only a successful type-two lookup
         * can set bit 1 and reach the second reaction below. */
        contact = 0;
        if (trigger_contains_actor(player_actor, (int *)&scene_trigger[id]) && !player_delay) {
            contact |= 1;
        } else {
            other = controller_find_masked(2, 0xFFFF);
            if (other && trigger_contains_actor(other->actor, (int *)&scene_trigger[id]) && !other_delay)
                contact |= 2;
        }

        /* Both targets share one duration across consecutive contacts. */
        if (contact) {
            if (!engaged) {
                duration = 0;
                for (i = 0; i < 4; i++)
                    COLOR[0][i] = COLOR[1][i] = COLOR[2][i] = -0x80;
                animation_start_primary(0x17);
            }
            duration = (u32)duration + 1;
            engaged = 1;
        } else {
            if (engaged) {
                duration = 0;
                RESTORE_COLOR();
                animation_start_primary(0x16);
            }
            engaged = 0;
            scene_trigger[id].x += (u32)step;
            if (scene_trigger[id].x > right || scene_trigger[id].x < left) {
                step = -step;
                scene_trigger[id].x += (u32)step;
            }
            if (step > 0)
                SELF->render &= ~0x10;
            else
                SELF->render |= 0x10;
        }
        SELF->x = (u32)scene_trigger[id].x << 8;

        if (((contact & 1) & (duration >= 4)) &&
            ((g_player_controller->health != 0) & (player_delay == 0))) {
            if (!(contact & 2)) {
                engaged = 0;
                duration = 0;
            }
            controller_apply_damage(g_player_controller, &damage);
            actor_set_input_map(g_player_controller->actor, (int)field_8009F988);
            sfx_play_panned(0xE7, 0, 0x3F);
            sound = random_uniform(2) + 0x10D;
            sfx_play_panned(sound, 0, sfx_pan_at_fixed_x(player_actor->x));
            actor_install_reaction((int)reaction_water_hazard, g_player_controller);
            g_current_controller->arg0 = 6;
            g_current_controller->arg1 = (struct Pickup *)player_actor;
            controller_clone_alloc(0x15, water_cycle_actor_palettes);
            animation_start_primary(0x16);
            RESTORE_COLOR();
            player_delay = 60;
        }
        if ((((contact >> 1) & 1) & (duration >= 4)) &&
            ((other->health != 0) & (other_delay == 0))) {
            engaged = 0;
            controller_apply_damage(other, &damage);
            sfx_play_panned(0xE7, 0, 0x3F);
            sound = random_uniform(2) + 0x10D;
            sfx_play_panned(sound, 0, sfx_pan_at_fixed_x(other->actor->x));
            actor_install_reaction((int)reaction_water_hazard, other);
            duration = 0;
            g_current_controller->arg0 = 6;
            g_current_controller->arg1 = (struct Pickup *)other->actor;
            controller_clone_alloc(0x15, water_cycle_actor_palettes);
            animation_start_primary(0x16);
            RESTORE_COLOR();
            other_delay = 60;
        }
        controller_wait(2);
        if (trigger_contains_actor(player_actor, (int *)&scene_trigger[test]) && (phase & 1))
            animation_advance((byte *)SELF);
        phase++;
    }
}
