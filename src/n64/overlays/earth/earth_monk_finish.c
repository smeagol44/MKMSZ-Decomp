#include "action_calls.h"
#include "experience.h"
#include "target_access.h"
#include "triples.h"

extern void controller_remove_masked(u16, u16);
extern u32 field_802E72C4;
extern short field_802F5E38;
extern void earth_hold_object_word(void), earth_fade_actor_to_full(void), earth_track_monk_sound(void), earth_draw_monk_effect(void);
extern void palette_release(short), texture_release(int), wess_stop_tag(int);
extern ParticleEmitter field_802F5C98, field_802F5D18;

#define SELF g_current_controller

void earth_finish_flying_monk(u32 *table, int fading, int palette_id, int fade_palette_id)
{
    short rate;
    short palette = palette_id, fade_palette = fade_palette_id;
    u32 offset;

    SELF->action = 0x502;
    controller_clone_alloc(0x15, earth_fade_actor_to_full);
    controller_clone_alloc(0x15, earth_track_monk_sound);
    /* A death during disappearance keeps the current stream cursor
     * for the very first pass. Later pairs always reload both offsets. */
    for (rate = 3; rate > 0; rate--) {
        if (!(short)fading) {
            offset = table[2];
            SELF->stream = (byte *)(field_802E72C4 + offset);
        } else {
            fading = 0;
        }
        animation_play_phase(rate);
        if (rate == 1) {
            wess_stop_tag(0x21);
            gameplay_sfx_wrapper(0xCC, 0, sfx_pan_from_view());
            controller_clone_alloc(0x15, earth_draw_monk_effect);
            field_802F5D18.bounce_y = SELF->args[0];
            field_802F5D18.x = SELF->actor->x >> 8;
            field_802F5D18.y = (SELF->actor->y >> 8) - 128;
            field_802F5D18.z = 0;
            SELF->arg0 = (int)&field_802F5D18;
            SELF->arg1 = (struct Pickup *)30;
            controller_remove_masked(0x55, 0xFFFF);
            controller_clone_alloc(0x55, earth_hold_object_word);
            /* On failure the actual successor may be an earlier child,
             * an unrelated process or zero. Do not use the return value. */
            TARGET_AT(short, SELF->next, 0x6DA) = 12;
        }
        offset = table[3];
        SELF->stream = (byte *)(field_802E72C4 + offset);
        animation_play_phase(rate);
    }
    /* Removal only changes list links. No yield or actor allocation
     * separates it from the texture and experience reads. */
    actor_list_remove(SELF->actor, &active_actors);
    texture_release((short)SELF->actor->texture_copy);
    palette_release(palette);
    palette_release(fade_palette);
    field_802F5E38--;
    award_scaled_experience(SELF, 25);
    if (!field_802F5E38) {
        while (field_802F5C98.threshold || field_802F5D18.threshold)
            controller_wait(2);
        field_802F5D18.countdown = 0;
        field_802F5C98.countdown = 0;
    }
    controller_exit_current();
}
