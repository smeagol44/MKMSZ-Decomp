/* Trigger boxes and the stage progress behind them. */
#include "action_calls.h"
#include "triples.h"
#include "scene_trigger.h"
#include "animation_frames.h"
#include "actors.h"

extern u16 g_stage_selector;
extern void pickup_presentation_spawn(void);
extern int stage_id;
/* Stage 4 call into the Prison bank at its local VMA. */
extern void prison_start_urn_scene(void);
extern void controller_remove_masked(u16, u16);
extern int view_height_above_floor;
extern byte *scene_floors;
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern Trigger *scene_trigger;
extern void stage_begin_scene_change(int);
extern int trigger_window_max_y;

int trigger_contains_actor(Actor *a, int *box)
{
    int x = a->x >> 8;
    int y = a->y >> 8;
    int hw = box[3] >> 1;
    if (x < box[0] - hw) return 0;
    if (box[0] + hw < x) return 0;
    if (box[1] < y) return 0;
    if (y < box[1] - box[4]) return 0;
    return 1;
}

int trigger_test_x(int x, int *r)
{
    int h;
    x >>= 8;
    h = r[3] >> 1;
    if (r[0] + h < x) return 0; if (x < r[0] - h) return 0; return 1;
}

/* Slot 5 of the Earth, Prison and Fortress trigger tables. Each dispatcher
 * passes the trigger index in a0 even though this target ignores it. */
void trigger_dispatch_stage_progress(int unused_index)
{
    switch (stage_id) {
    case 4:
        prison_start_urn_scene();
        return;
    case 3:
        if ((short) g_stage_selector == 6) {
            g_stage_selector = 7;
            controller_clone_alloc(0x15, pickup_presentation_spawn);
        }
        return;
    }
}

void trigger_apply_prison_height_limit(int trigger_index)
{
    int max_y, origin;
    byte *player;

    if (stage_id == 4) {
        origin = view_height_above_floor;
        player = (byte *)player_actor;
        /* This subtype indexes the 0xB8-byte floor records with its first
         * payload word. trigger_window_max_y is trigger_window.max_y. */
        max_y = (*(int *)(scene_floors + scene_trigger[trigger_index].arg0 * 0xB8 + 4) << 8) - origin;
        trigger_window_max_y = max_y;
        if ((max_y < ((*(int *)(player + 0x30) - origin) - 0x6E00)) && (g_player_controller->action != 0x30F)) {
            player_set_horizontal_velocity((byte *) player, 0U);
            controller_remove_masked(0x56U, 0xFFFFU);
            controller_wait(0x1E);
            stage_begin_scene_change(0x14);
        }
    }
}
