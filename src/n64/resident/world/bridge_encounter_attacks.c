#include "damage.h"
#include "action_calls.h"
#include "encounter_pose.h"

extern Controller *prison_bridge_boss;
extern Actor *encounter_actor;
extern byte *prison_bridge_boss_file;
extern EncounterRegion field_800A4DF8[], field_800A4E10[];
extern int field_802C1010;
/* The 0x20 and 0x21 routes in 8006F1CC select Bridge. */
extern int bridge_802F2204;
extern struct {
    short field0[3];
    byte pad06[0x1E];
    int field24;
    byte pad28[0xC];
    int field34[3];
    byte pad40[0x12];
    short field52[2];
} bridge_802F1E40;
extern int sfx_descriptor_status(int);
extern int random_uniform(unsigned int);
extern void reaction_hazard_push_signed(void), reaction_knockdown(void);
extern void sfx_play_panned(int, int, int), sfx_stop_descriptor(int);
extern void scene_select_pose_stream(byte *, int);
extern void pickup_action(void);
extern void bridge_802F0D08(void), bridge_802F0DF8(void);
extern void bridge_emit_attack_effects(void);

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define SCALED(word) ((u32)((int)((u32)(word) * 0x70) >> 8) << 8)
#define MIRRORED() (encounter_actor->render & 0x10)

static __inline__ int anchor_x(void)
{
    u32 offset = SCALED(prison_bridge_boss_pose[9].x);
    u32 x = encounter_actor->x;

    if (!MIRRORED())
        return x - offset;
    return offset + x;
}

#define HEIGHT(dest) \
    x = anchor_x() + (MIRRORED() ? -0x8A00 : 0x8A00); \
    player = player_actor; \
    distance = ABS(x - player->x) >> 8; \
    distance <<= 6; \
    distance /= 512; \
    distance = 108 - distance; \
    dest = (encounter_actor->y + ((u32)player->body_height << 9)) - ((u32)distance << 9)

static __inline__ int swap_word(u32 u)
{
    return (u >> 24) | (((int)u >> 8) & 0xFF00) | ((u << 8) & 0xFF0000) | (u << 24);
}

static __inline__ int anchor_pixel_x(int shift)
{
    u32 offset = SCALED(prison_bridge_boss_pose[9].x);
    u32 x = encounter_actor->x;

    if (!MIRRORED())
        return (int)(x - offset + shift) >> 8;
    return (int)(offset + x + shift) >> 8;
}

void bridge_boss_place_emitter(void)
{
    int shift;

    if (sfx_descriptor_status(0x211) != 3)
        sfx_play_panned(0x211, 0, 0);
    bridge_802F1E40.field0[0] = -190;
    bridge_802F1E40.field0[1] = 90;
    bridge_802F1E40.field0[2] = 0;
    bridge_802F1E40.field52[0] = 50;
    bridge_802F1E40.field52[1] = 54;
    bridge_802F1E40.field24 = 7;
    if (MIRRORED()) {
        shift = -0xC800;
    } else {
        bridge_802F1E40.field0[0] = 190;
        shift = 0x7800;
    }
    /* The +6F8 argument word here carries a Y coordinate. */
    g_current_controller->arg1 = (struct Pickup *)(SCALED(prison_bridge_boss_pose[9].y) + encounter_actor->y);
    bridge_802F1E40.field34[0] = anchor_pixel_x(shift);
    bridge_802F1E40.field34[1] = (int)(SCALED(prison_bridge_boss_pose[9].y) + encounter_actor->y - 0x1200) >> 8;
    bridge_802F1E40.field34[2] = 0;
    bridge_802F1E40.field24 = 7;
    controller_exit_current();
}

void bridge_boss_kind_20_ranged(void)
{
    u16 damage = 3;
    short loops;
    int frame, distance, hits;
    u32 *stream;
    int x;
    Actor *player;
    register u32 seed1 __asm__("$17");
    register u32 seed4 __asm__("$20");
    u32 tick, pulse;

    scene_select_pose_stream(prison_bridge_boss_file, 15);
    /* 8006EC18 and 8006EDE4 test s4 and s1 before their first increments.
     * Keep the capture after 80067CD0, which does not touch either. */
    __asm__ __volatile__("" : "=r"(seed1), "=r"(seed4));
    pulse = seed1;
    tick = seed4;
    hits = 0;
    loops = 6;
    stream = (u32 *)g_current_controller->stream;
    prison_bridge_boss_pose->frame = 0;
    do {
        frame = encounter_pose_step_forward();
        if (((frame == 9) | (frame == 11)) && encounter_test_pose_region(field_800A4DF8, 1) == 0x8000) {
            if (g_player_controller->health && !(hits++ & 3)) {
                HEIGHT(g_player_controller->args[7]);
                if ((g_player_controller->action & ~1) == 0x700)
                    damage = 3;
                else
                    damage = 5;
                controller_apply_damage(g_player_controller, &damage);
                if (encounter_actor->x > player_actor->x)
                    g_player_controller->args[6] = -2;
                else
                    g_player_controller->args[6] = 2;
                if ((g_player_controller->action & ~1) != 0x700 || !g_player_controller->health)
                    actor_install_reaction((int)reaction_hazard_push_signed, g_player_controller);
                else
                    controller_clone_alloc(0x15, bridge_802F0DF8);
            }
        }
        if (!(tick++ & 1)) {
            if (!(pulse++ & 1))
                sfx_play_panned(0x216, 0, 0);
            if (!(pulse & 3))
                sfx_play_panned(random_uniform(3) + 0x218, 0, 0);
            field_802C1010 = 1;
            controller_clone_alloc(0x15, bridge_emit_attack_effects);
        }
        if ((frame >= 12) & (loops > 0)) {
            loops--;
            prison_bridge_boss_pose->frame = 7;
        }
        controller_wait(2);
    } while (frame < swap_word(stream[1]) - 1);
    prison_bridge_boss->args[0] = 30;
}

void bridge_boss_kind_21_ranged(void)
{
    u16 damage = 3;
    short loops;
    int frame, distance, hits;
    u32 *stream;
    int x;
    Actor *player;
    int count;

    scene_select_pose_stream(prison_bridge_boss_file, 15);
    hits = 0;
    count = 0;
    loops = 6;
    stream = (u32 *)g_current_controller->stream;
    prison_bridge_boss_pose->frame = 0;
    do {
        count++;
        frame = encounter_pose_step_forward();
        if (((frame == 9) & (count > 16)) && encounter_test_pose_region(field_800A4E10, 0) == 0x8000) {
            if (g_player_controller->health && !(hits++ & 1)) {
                HEIGHT(bridge_802F2204);
                damage = (g_player_controller->action & 0xFFFE) == 0x700 ? 3 : 5;
                if ((controller_apply_damage(g_player_controller, &damage) & 0xFFFF) == 0x8000)
                    install_action(g_player_controller, g_player_controller->airborne_ticks ? reaction_knockdown : pickup_action);
                controller_clone_alloc(0x15, bridge_802F0D08);
            }
        }
        if (frame == 9) {
            field_802C1010 = 1;
            controller_clone_alloc(0x15, bridge_boss_place_emitter);
        }
        if ((frame >= 12) & (loops > 0)) {
            loops--;
            prison_bridge_boss_pose->frame = 7;
        }
        controller_wait(2);
    } while (frame < swap_word(stream[1]) - 1);
    bridge_802F1E40.field24 = 0;
    sfx_stop_descriptor(0x211);
    prison_bridge_boss->args[0] = 30;
}
