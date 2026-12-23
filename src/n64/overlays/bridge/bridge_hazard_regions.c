#include "action_calls.h"
#include "damage.h"
#include "stage_sound.h"
#include "trigger_switch.h"
#include "event_region.h"

extern int prison_bridge_boss_active;
extern byte bridge_boss_active;
extern void reaction_hazard_hit_process(void);
extern void sfx_play_panned(int, int, int);
extern signed char sfx_pan_at_world_x(int);
extern void bridge_flicker_objects(void);
extern Trigger *scene_blocks;
extern signed char scene_block_active[];
#define ABS(x) ((x) < 0 ? -(x) : (x))
#define REGION scene_objects[regions[i]]
#define TRIGGER scene_blocks[ids[i]]

void bridge_hazard_regions(void)
{
    short state[2];
    byte gap[8]; /* Unidentified stack interval before the message. */
    StageSound sound;
    u16 damage = 1;
    int y;
    int i, distance, nearest = 0, d;
    short *modes, *regions, *ids;
    short active = 0;

    sfx_play_tagged(0x116, g_current_controller->args[1] + 0x30, 0, &sound.trigger);
    sound.trigger.level = 0;
    sound.trigger.pan = 0;
    wess_queue_tag_update(g_current_controller->args[1] + 0x30, &sound);
    modes = (short *)g_current_controller->arg0;
    state[0] = modes[0];
    state[1] = modes[1];
    regions = (short *)g_current_controller->arg1;
    ids = (short *)g_current_controller->args[0];
    y = scene_objects[regions[0]].y;
    if (modes[0] == 2) scene_objects[regions[0]].y += 10000;
    if (modes[1] == 2) scene_objects[regions[1]].y += 10000;
    for (;;) {
        distance = 400000;
        for (i = 0; i < 2; i++) {
            d = ABS(REGION.x - (player_actor->x >> 8));
            if (d < distance) { distance = d; nearest = i; }
            if (modes[i] != state[i]) {
                switch (modes[i]) {
                case 0:
                    state[i] = modes[i];
                    REGION.y -= 10000;
                    break;
                case 2:
                    if (state[i] == 1) {
                        if (!controller_find_masked(0x4F, 0xFFFF)) {
                            state[i] = modes[i];
                            REGION.y += 10000;
                        }
                    } else {
                        state[i] = 1;
                        g_current_controller->arg0 = i;
                        g_current_controller->arg1 = (struct Pickup *)regions;
                        g_current_controller->args[0] = (u32)ids;
                        controller_clone_alloc(0x4F, bridge_flicker_objects);
                    }
                    break;
                }
            }
            if (state[i] == 0) scene_block_active[ids[i]] = 1;
            else if (state[i] == 2) scene_block_active[ids[i]] = 0;
        }
        distance >>= 2;
        if (state[nearest] == 2) {
            sound.trigger.level = 0;
            sound.trigger.pan = 0;
            wess_queue_tag_update(g_current_controller->args[1] + 0x30, &sound);
        } else {
            if (distance > 127) distance = 127;
            distance = 127 - distance;
            if (ABS(scene_objects[regions[nearest]].y - (player_actor->y >> 8)) > 300)
                sound.trigger.level = 0;
            else sound.trigger.level = distance;
            sound.trigger.pan = sfx_pan_at_world_x(scene_objects[regions[nearest]].x);
            wess_queue_tag_update(g_current_controller->args[1] + 0x30, &sound);
        }
        for (i = 0; i < 2; i++) {
            if (REGION.y == y && scene_block_active[ids[i]] && player_actor->y > ((TRIGGER.y - TRIGGER.height) * 256) &&
                (REGION.x * 256) <= actor_right_fixed(player_actor) && (REGION.x * 256) >= actor_left_fixed(player_actor) &&
                ((g_player_controller->action != 0x502) & (g_player_controller->action != 0x509))) {
                if (!active) {
                    active = i + 1;
                    sfx_play_panned(0x117, 0, sfx_pan_at_world_x(REGION.x));
                    controller_apply_damage(g_player_controller, &damage);
                    if (prison_bridge_boss_active || bridge_boss_active) {
                        if (!i) g_player_controller->args[6] = (scene_objects[regions[0]].x * 256) - 0x6400;
                        else g_player_controller->args[6] = (REGION.x * 256) + 0x6400;
                    } else g_player_controller->args[6] = REGION.x * 256;
                    g_player_controller->saved_entry = reaction_hazard_hit_process;
                    actor_install_reaction((int)reaction_hazard_hit_process, g_player_controller);
                }
            } else if (active == i + 1) active = 0;
        }
        controller_wait(2);
    }
}
