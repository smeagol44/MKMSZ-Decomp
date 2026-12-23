/* Earth boss: decisions, strikes and approach. */
#include "damage.h"
#include "action_calls.h"
#include "encounter_pose.h"
#include "contact_bounds.h"
#include "restart.h"
#include "actors.h"
#include "earth_regions.h"

extern Actor *encounter_actor;
extern Controller *earth_boss;
extern int earth_boss_file;
extern int game_clock;
extern short D_80111FF4;
extern EncounterRegion D_800A4C80;
extern void reaction_hazard_high_launch(void);
extern int sfx_pan_at_fixed_x(int);
extern void scene_select_pose_stream(int, int);
extern EncounterRegion D_800A4C68;
extern void reaction_moving_model_hit(void);
extern EncounterRegion D_800A4C20;
extern EncounterRegion D_800A4C38;
extern void reaction_hazard_launch(void);
#define SWAP32(x)                                                                             \
    (((x) >> 24) | (((int)(x) >> 8) & 0xFF00) | (((x) << 8) & 0xFF0000) | (((x) << 24) & 0xFF000000))
extern void animation_play_primary(u16 ticks, short index);
extern void reaction_preamble(int, int, int, int);
extern void monk_drop_weapon(Actor *);
extern void sfx_play_hit_37_or_38(void);
extern void earth_player_throw_reaction(void);
extern void earth_boss_run(void);
extern byte field_800B12DC[];
extern void effect_create_actor(int, byte *, int, int, int, int);
typedef struct {
    byte pad[0x2C];
    int x, y;
    byte pad34[0x14];
} Region;
extern u16 health_by_kind[];
extern short D_802E7DC8;
extern short D_800C25A2;
extern void install_action(Controller *p, Process entry);
extern void finish_earth_encounter(void);
extern EncounterPose *earth_boss_pose;
extern int earth_boss_active;
extern short D_800C114E;
extern void earth_boss_lift_reaction(void);
#define ABS(x) ((x) < 0 ? -(x) : (x))
/* Scale pose 1 Y by 224/256 and truncate to whole units before
 * adding it to actor Y. Preserve the low word of each operation. */
#define SCALED_Y(y) ((u32)((int)((u32)(y) * 0xE0) >> 8) << 8)
#define LIFT scene_objects[D_800C114E]

int earth_check_boss_lift_contact(void)
{
    if (earth_boss_active) {
        if (ABS((encounter_actor->x >> 8) - LIFT.x) < 166 &&
            LIFT.y > ((int)(SCALED_Y(earth_boss_pose[1].y) + encounter_actor->y) >> 8) - 20) {
            install_action(earth_boss, earth_boss_lift_reaction);
            return 1;
        }
        return 0;
    }
    return 0;
}

int earth_test_pose_region(EncounterRegion *region)
{
    u32 dx;
    int x, fx;
    if (g_player_controller->action != 0x503) {
        dx = POSE_OFFSET(earth_boss_pose[region->part].x, 0xE0);
        fx = encounter_actor->x;
        if (!(encounter_actor->render & 0x10)) x = (int)(fx - dx) >> 8;
        else x = (int)(dx + fx) >> 8;
        return player_overlaps_encounter_region(region, x,
            (int)(POSE_OFFSET(earth_boss_pose[region->part].y, 0xE0) + encounter_actor->y) >> 8);
    }
    return 0x4000;
}

void earth_boss_guard_above(void)
{
    int done, count, frame;
    u32 *stream;
    frame = 0;
    g_current_controller->action = 0x700;
    scene_select_pose_stream(earth_boss_file, 5);
    done = 0;
    count = 0;
    stream = (u32 *)g_current_controller->stream;
    earth_boss_pose->frame = 0;
    do {
        if (!done) {
            if (frame < 5)
                frame = encounter_pose_step_forward();
            else
                count++;
        } else
            frame = encounter_pose_step_reverse();
        if (count >= 31 || !g_player_controller->airborne_ticks)
            done = 1;
        if (done && g_player_controller->airborne_ticks) {
            done = 0;
            count = 0;
        }
        controller_wait(2);
    } while ((!done && frame < (int)SWAP32(stream[1]) - 1) || (done && frame >= 2));
}

void earth_player_fragment_reaction(void)
{
    monk_drop_weapon(g_current_controller->actor);
    g_player_controller->args[6] = player_actor->x + ((player_actor->render & 0x10) ? -1 : 1);
    reaction_preamble(2, 0, 0, 0);
    gameplay_sfx_wrapper(0x11, 0, sfx_pan_from_view());
    sfx_play_hit_37_or_38();
    animation_play_primary(4, 0x1C);
    action_exit(g_current_controller->actor);
}

void earth_boss_heavy_strike(void)
{
    u16 damage;
    int triggered = 0, frame, x;
    u32 *stream, word;
    damage = 0x21;
    D_80111FF4 = game_clock;
    scene_select_pose_stream(earth_boss_file, 5);
    stream = (u32 *)g_current_controller->stream;
    if (g_current_controller->action != 0x700)
        earth_boss_pose->frame = 0;
    gameplay_sfx_wrapper(0xAD, 6, (signed char)sfx_pan_at_fixed_x(encounter_actor->x));
    do {
        frame = encounter_pose_step_forward();
        if (((!triggered) & (frame >= 20)) && frame < 23 &&
            earth_test_pose_region(&D_800A4C80) == 0x8000) {
            controller_apply_damage(g_player_controller, &damage);
            x = encounter_actor->x;
            g_player_controller->saved_entry = reaction_hazard_high_launch;
            g_player_controller->args[6] = x;
            actor_install_reaction((int)reaction_hazard_high_launch, g_player_controller);
            earth_boss->args[0] = 5;
            triggered = 1;
        }
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)(((word >> 24) | (((int)word >> 8) & 0xff00) |
                            ((word << 8) & 0xff0000) | ((word << 24) & 0xff000000)) -
                           1));
}

void earth_boss_low_strike(void)
{
    u16 damage;
    int triggered = 0, frame, x;
    u32 *stream, word;
    damage = 0x10;
    scene_select_pose_stream(earth_boss_file, 0xC);
    stream = (u32 *)g_current_controller->stream;
    earth_boss_pose->frame = 0;
    do {
        frame = encounter_pose_step_forward();
        if (((!triggered) & (frame < 7)) && earth_test_pose_region(&D_800A4C68) == 0x8000) {
            controller_apply_damage(g_player_controller, &damage);
            x = encounter_actor->x;
            g_player_controller->saved_entry = reaction_moving_model_hit;
            g_player_controller->args[6] = x;
            actor_install_reaction((int)reaction_moving_model_hit, g_player_controller);
            triggered = 1;
        }
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)(((word >> 24) | (((int)word >> 8) & 0xff00) |
                            ((word << 8) & 0xff0000) | ((word << 24) & 0xff000000)) -
                           1));
}

void earth_boss_quick_strike(void)
{
    u16 damage;
    int triggered = 0, frame, x;
    u32 *stream, word;
    damage = 0x10;
    scene_select_pose_stream(earth_boss_file, 0xB);
    stream = (u32 *)g_current_controller->stream;
    earth_boss_pose->frame = 0;
    do {
        frame = encounter_pose_step_forward();
        if (((!triggered) & (frame < 5)) && earth_test_pose_region(&D_800A4C20) == 0x8000) {
            controller_apply_damage(g_player_controller, &damage);
            x = encounter_actor->x;
            g_player_controller->saved_entry = reaction_moving_model_hit;
            g_player_controller->args[6] = x;
            actor_install_reaction((int)reaction_moving_model_hit, g_player_controller);
            triggered = 1;
        }
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)(((word >> 24) | (((int)word >> 8) & 0xff00) |
                            ((word << 8) & 0xff0000) | ((word << 24) & 0xff000000)) -
                           1));
}

void earth_boss_long_strike(void)
{
    u16 damage;
    int triggered = 0, frame, x;
    u32 *stream, word;
    damage = 0x19;
    scene_select_pose_stream(earth_boss_file, 0xA);
    stream = (u32 *)g_current_controller->stream;
    earth_boss_pose->frame = 0;
    do {
        frame = encounter_pose_step_forward();
        if (((!triggered) & (frame >= 13)) && frame < 17 &&
            earth_test_pose_region(&D_800A4C38) == 0x8000) {
            controller_apply_damage(g_player_controller, &damage);
            x = encounter_actor->x;
            g_player_controller->saved_entry = reaction_hazard_launch;
            g_player_controller->args[6] = x;
            actor_install_reaction((int)reaction_hazard_launch, g_player_controller);
            earth_boss->args[0] = 5;
            triggered = 1;
        }
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)(((word >> 24) | (((int)word >> 8) & 0xff00) |
                            ((word << 8) & 0xff0000) | ((word << 24) & 0xff000000)) -
                           1));
}

/* The action and facing-dependent X limit can preserve one hit point.
 * Use the current controller to choose restart versus replacement. */
void earth_boss_apply_damage(int amount)
{
    int scaled = amount * (6 - D_802E7DC8) >> 2;
    u16 remaining;
    short limit;
    if (scaled <= 0) scaled = 1;
    remaining = earth_boss->health - scaled;
    earth_boss->health = remaining;
    limit = (short)health_by_kind[encounter_actor->kind] / 3;
    if ((short)remaining < limit) D_800C25A2 = 1;
    if ((short)earth_boss->health <= 0) {
        earth_boss->health = 0;
        if (encounter_actor->render & 0x10) {
            if (encounter_actor->x > 0x220700) goto alive;
        } else {
            if (encounter_actor->x <= 0x1C12FF) goto alive;
        }
        if (earth_boss->action == 0x300) {
        alive:
            earth_boss->health = 1;
            return;
        }
        if (g_current_controller != earth_boss) {
            install_action(earth_boss, finish_earth_encounter);
            return;
        }
        RESUME_WITH_TARGET(finish_earth_encounter);
    }
}

void earth_check_throw_window(void)
{
    byte *stream = g_current_controller->stream;
    int done = 0;
    int frame;
    u32 word;
    earth_boss_pose->frame = 0x13;
    do {
        frame = encounter_pose_step_forward();
        if ((!done & (frame >= 20)) && frame < 23 && earth_test_pose_region(&D_800A4C80) == 0x8000) {
            done = 1;
            g_player_controller->args[6] = 0;
            g_player_controller->saved_entry = earth_player_throw_reaction;
            actor_install_reaction((int)earth_player_throw_reaction, g_player_controller);
        }
        controller_wait(2);
        word = *(u32 *)(stream + 4);
    } while (frame < (int)SWAP32(word) - 1);
    earth_boss->args[0] = 10;
    RESUME_WITH_TARGET(earth_boss_run);
}

void earth_boss_step_dust(void)
{
    int n = 7;
    int dx = 0;
    int dy = 0;
    int fx, off, x;
    if (earth_boss->action == 0x300) {
        n = 6;
    } else if (g_current_controller->args[6] == 6 && (encounter_actor->render & 0x10)) {
        dx = 0x3200;
        n = 6;
        dy = 0x2800;
    } else if (!(encounter_actor->render & 0x10)) {
        dx = 0x2800;
        dy = -0x1400;
        if (g_current_controller->args[6] == 11) {
            n = 6;
            dx = 0;
            dy = 0x1400;
        }
    }
    g_current_controller->actor = 0;
    off = (earth_boss_pose[g_current_controller->args[6]].x * 0xE0 >> 8) << 8;
    fx = encounter_actor->x;
    x = (!(encounter_actor->render & 0x10) ? fx - off : off + fx) + dx;
    effect_create_actor(3, field_800B12DC, x, encounter_actor->y + dy, n, 0x30);
    if (g_current_controller->actor) *(short *)&g_current_controller->actor->draw_priority = -3;
    controller_exit_current();
}
