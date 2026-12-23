#include "action_calls.h"
#include "damage.h"
#include "stage_sound.h"
#include "scene_playback.h"
#include "target_access.h"

extern int actor_bottom_fixed(Actor *), actor_top_fixed(Actor *);
extern int field_802C0FF0;
extern int random_uniform(unsigned int n);
extern void player_death_by_contact(void), reaction_model_contact(void);
extern signed char sfx_pan_at_world_x(int x);
extern int sfx_descriptor_level(int slot);
extern int scene_advance_from_source(int target_id, int source_id);

#define VOLUME(id) ((signed char)sfx_descriptor_level(id))
#define FIXED(value) ((int)((u32)(value) << 8))
#define MODEL(id) scene_objects[(id)]
#define X(id) MODEL(id).transform[SCENE_X]
#define Y(id) MODEL(id).transform[SCENE_Y]
#define Z(id) MODEL(id).transform[SCENE_Z]
#define DIST(a, b) (((a) - (b)) >= 0 ? (a) - (b) : (b) - (a))
#define SAVE_ORIGIN(id) do {     \
    MODEL(id).origin_x = X(id);   \
    MODEL(id).origin_y = Y(id);   \
    MODEL(id).origin_z = Z(id);   \
} while (0)

/* Earth supplies one count-prefixed list. Fortress also supplies an
 * equally long peer list, seeded in lockstep but using its own source.
 * Damage is in/out and persists across contacts for this controller. */
void run_model_contact_hazards(void)
{
    short *ids = (short *)g_current_controller->args[6];
    short *peers = (short *)g_current_controller->args[7];
    u16 damage = (difficulty + 2) * 2;
    int i, id, frame, distance, level;

    for (i = 1; i <= ids[0]; i++) {
        MODEL(ids[i]).frame_index = random_uniform(MODEL(ids[1]).frame_count - 1);
        SAVE_ORIGIN(ids[i]);
        if (peers) {
            MODEL(peers[i]).frame_index = MODEL(ids[i]).frame_index;
            SAVE_ORIGIN(peers[i]);
        }
    }

    for (;;) {
        /* Any nearby primary wakes both complete lists for one pass. */
        i = 1;
        do {
            if (DIST(player_actor->y >> 8, Y(ids[i])) < 901 &&
                DIST(player_actor->x >> 8, X(ids[i])) < 686) {
                i = 0;
            } else if (++i > ids[0]) {
                i = 1;
                controller_wait(2);
            }
        } while (i);

        for (i = 1; i <= ids[0]; i++) {
            id = ids[i];
            frame = scene_advance_from_source(id, ids[1]);
            if (peers)
                scene_advance_from_source(peers[i], peers[1]);

            if (DIST(player_actor->y >> 8, Y(id)) < 901) {
                distance = DIST(X(id), player_actor->x >> 8);
                if (distance < VOLUME(0x30) * 4 + 150 && frame == 9) {
                    int range = VOLUME(0x30) * 4;
                    int falloff = distance - 150;
                    level = (range - falloff) >> 2;
                    if (level > VOLUME(0x30)) level = VOLUME(0x30);
                    sfx_play_at_level(0x30, 0, sfx_pan_at_world_x(X(id)), level);
                }
                if (distance < VOLUME(0x1D) * 4 + 150 && frame == 29) {
                    int range = VOLUME(0x1D) * 4;
                    int falloff = distance - 150;
                    level = (range - falloff) >> 2;
                    if (level > VOLUME(0x1D)) level = VOLUME(0x1D);
                    sfx_play_at_level(0xAB, 0, sfx_pan_at_world_x(X(id)), level);
                }

                if (((((unsigned)frame - 9 < 2) | (frame == 29)) || frame == 30) &&
                    distance < 250 && g_player_controller->action != 0x502 &&
                    actor_bottom_fixed(player_actor) - 0xD800 > FIXED(Y(id)) + 0x124F8 &&
                    FIXED(X(id)) <= actor_right_fixed(player_actor) &&
                    FIXED(X(id)) >= actor_left_fixed(player_actor)) {
                    if (distance < 20 || !g_player_controller->health) {
                        Controller *child, *player;
                        player_actor->layer = field_802C0FF0 + 1;
                        g_current_controller->args[3] = 18;
                        g_current_controller->args[2] = player_actor->z;
                        g_current_controller->arg0 = actor_left_fixed(player_actor);
                        g_current_controller->arg1 = (struct Pickup *)actor_right_fixed(player_actor);
                        g_current_controller->args[0] = actor_top_fixed(player_actor);
                        g_current_controller->args[1] = actor_bottom_fixed(player_actor);
                        child = controller_clone_alloc(0x15, spawn_contact_burst);
                        /* This actor publication is the install call's
                         * delay slot even when the clone returned zero. */
                        player = g_player_controller;
                        TARGET_DELAY_SLOT_AT(Actor *, child, 0x6E0) = player_actor;
                        install_action(player, player_death_by_contact);
                    } else {
                        int x;
                        controller_apply_damage(g_player_controller, &damage);
                        x = X(id);
                        g_player_controller->saved_entry = reaction_model_contact;
                        g_player_controller->args[6] = (u32)x << 8;
                        actor_install_reaction((int)reaction_model_contact, g_player_controller);
                    }
                }
            }
        }
        controller_wait(2);
    }
}
