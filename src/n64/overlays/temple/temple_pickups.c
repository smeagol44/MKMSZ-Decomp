#include "action_calls.h"
#include "scene_trigger.h"
#include "stage_sound.h"

extern int view_position[3];
extern int view_position_y;
extern signed char sfx_pan_at_fixed_x(int x);
extern void wess_stop_tag(int);
extern short g_stage_selector;
extern Trigger *scene_trigger;
/* Persistent overlay storage. */
extern StageSound field_802F1A88;
extern StageSound field_802F1AA0;
extern int temple_802F1AB4;
#define ACTIVE ((scene_trigger[0].flags & 0x80) && scene_trigger[0].active)
#define LEVEL (105 - ((view_position[0] + 0x1E4100) >> 11))

void temple_update_map_area_audio(void)
{
    if (g_stage_selector < 2) return;
    if (temple_802F1AB4 == 0) {
        if (view_position_y < 300000) return;
    } else if (!ACTIVE && field_802F1A88.trigger.pan != 127) {
        field_802F1A88.trigger.pan = 127;
        wess_stop_tag(8);
        wess_stop_tag(9);
        temple_802F1AB4 = -1;
    }
    if (temple_802F1AB4 == -1) {
        if (view_position[0] > -0x1AFC00) return;
        sfx_play_tagged(0x3A, 9, 0, &field_802F1AA0.trigger);
        temple_802F1AB4 = 1;
    }
    if (temple_802F1AB4 == 0 && view_position[0] <= -0x1AFC00) {
        if (ACTIVE) sfx_play_tagged(0x39, 8, 0, &field_802F1A88.trigger);
        sfx_play_tagged(0x3A, 9, 0, &field_802F1AA0.trigger);
        temple_802F1AB4 = 1;
    } else if (temple_802F1AB4 == 1) {
        if (view_position[0] > -0x1AFC00) {
            wess_stop_tag(8);
            wess_stop_tag(9);
            temple_802F1AB4 = 0;
            return;
        }
        if (ACTIVE) {
            field_802F1A88.trigger.pan = sfx_pan_at_fixed_x(g_current_controller->actor->x);
            field_802F1A88.trigger.level = LEVEL;
            wess_queue_tag_update(8, &field_802F1A88);
        }
        field_802F1AA0.trigger.pan = 0;
        field_802F1AA0.trigger.level = LEVEL;
        wess_queue_tag_update(9, &field_802F1AA0);
    }
}
