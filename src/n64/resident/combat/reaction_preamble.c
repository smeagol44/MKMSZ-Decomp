#include "actors.h"
#include "motion_status.h"

extern void sfx_stop_descriptor(int), actor_release_attachment(Controller *);
extern void reaction_begin_facing_opponent(void), reaction_begin_facing_x(void), actor_apply_normal_palette(void);

extern int field_802F6368, field_802F63E8, field_802F6468;
extern int field_802F64E8, field_802F6568, field_802F65E8;
extern Process field_800A1300[], block_hook_by_kind[], hit_hook_by_kind[];

/* Reaction preamble. The two callback slots are passed as o32 words. */
void reaction_preamble(int mode_word, int airborne, int subtype_word, int finish)
{
    Process handler;
    u16 mode = mode_word;
    u16 subtype = subtype_word;

    if (g_current_controller->actor->kind == 8) {
        field_802F6368 = 0;
        field_802F63E8 = 0;
        field_802F6468 = 0;
        field_802F64E8 = 0;
        field_802F6568 = 0;
        field_802F65E8 = 0;
        sfx_stop_descriptor(0x77);
        sfx_stop_descriptor(0x76);
    }
    if (g_current_controller->actor->kind == 0x1B)
        sfx_stop_descriptor(0x1C9);
    if (g_current_controller == g_player_controller)
        sfx_stop_descriptor(0x4A);
    if (g_current_controller->rope_attached)
        actor_release_attachment(g_current_controller);

    switch (mode) {
    case 0:
        g_current_controller->action = 0x503;
        reaction_begin_facing_opponent();
        goto common;
    case 1:
        airborne = 0;
        reaction_begin_facing_opponent();
        g_current_controller->hit_streak++;
        g_current_controller->combo_hits = 0;
        handler = block_hook_by_kind[g_current_controller->actor->kind];
        goto dispatch;
    case 2:
        g_current_controller->action = 0x503;
        reaction_begin_facing_x();
    common:
        handler = hit_hook_by_kind[g_current_controller->actor->kind];
    dispatch:
        if (handler)
            handler();
        break;
    }

    if (subtype && g_current_controller->actor->kind == 0x1D) {
        g_current_controller->combo_hits--;
        /* 800A130C also serves as a byte table. Preserve the raw index. */
        (*(Process *)((u32)field_800A1300 + subtype * 4))();
    }
    if (g_current_controller->actor->kind != 0x1D || g_current_controller->actor->tag != 0x40)
        actor_apply_normal_palette();
    if (airborne && controller_motion_status(g_current_controller->actor) == MOTION_STATUS_ACTIVE)
        ((Process)airborne)();
    if (finish)
        ((Process)finish)();
}
