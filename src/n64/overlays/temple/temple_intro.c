#include "action_calls.h"
#include "scene_trigger.h"
#include "stage_sound.h"

extern Trigger *scene_trigger;
extern byte *field_80291C10;
extern short temple_intro_line, field_802F1A80;
extern int field_800EEC1C;
extern u32 particle_arena_payload;
extern StageSound temple_intro_sound;

extern int palette_acquire(byte *, short, short);
extern void palette_release(short);
extern void player_set_horizontal_velocity(byte *, u32);
extern void arena_rewind(u32);

void temple_play_intro(void)
{
    int palette;
    u32 offset;
    short i;
    register u32 palette_offset __asm__("$4");
    register byte *volume __asm__("$16");

    controller_wait(60);
    scene_trigger[16].active = 1;
    trigger_window.fade = 0;
    trigger_window.fade_step = 8;

    palette_offset = 0x458D0;
    palette = palette_acquire(field_80291C10 + palette_offset, 256, 0);
    /* This selector publishes the actor at controller +6E0. See the
     * input lock and stage census in docs/campaigns/omega/11/omega11-temple.md. Reuse
     * the address temporary for the bank-relative stream offset. */
    offset = (u32)field_80291C10;
    actor_from_selector((u32 *)offset, 0, field_80291C10, 1);
    offset = *(u32 *)offset;
    g_current_controller->stream = field_80291C10 + offset;
    g_current_controller->actor->texture_copy = 0x21;
    g_current_controller->actor->palette = palette - 0x80;
    g_current_controller->actor->render = 0x50;
    g_current_controller->actor->flags = 0x12;
    g_current_controller->actor->x = -0x1A7300;
    g_current_controller->actor->y = 0;
    g_current_controller->actor->layer = 0;
    g_current_controller->actor->body_height = 108;
    actor_list_insert(g_current_controller->actor, &active_actors);
    animation_rate_init(3);
    for (i = 0; i < 90; i++) {
        if (i == 30) {
            switch (temple_intro_line) {
            case 0:
                gameplay_sfx_wrapper(0x41, 0, sfx_pan_from_view());
                break;
            case 1:
                gameplay_sfx_wrapper(0x42, 0, sfx_pan_from_view());
                break;
            }
            if (++temple_intro_line >= 2)
                temple_intro_line = 0;
        }
        animation_rate_advance();
        controller_wait(2);
    }
    sfx_play_tagged(0x43, 3, sfx_pan_from_view(), &temple_intro_sound.trigger);
    offset = *(u32 *)(field_80291C10 + 0xC);
    g_current_controller->stream = field_80291C10 + offset;
    animation_play_phase(2);
    offset = *(u32 *)(field_80291C10 + 0xAC);
    g_current_controller->stream = field_80291C10 + offset;
    animation_rate_init(2);

    /* The tag update takes the full 20-byte payload. Hold the volume
     * byte address across waits and replace the adjacent pan each time. */
    volume = temple_intro_sound.message + 4;
    player_set_horizontal_velocity((byte *)g_current_controller->actor, 0x90000);
    for (i = 0; i < 30; i++) {
        volume[0] -= 3;
        volume[1] = sfx_pan_from_view();
        wess_queue_tag_update(3, volume - 4);
        animation_rate_advance();
        controller_wait(2);
    }
    actor_list_remove(g_current_controller->actor, &active_actors);
    /* Unlinking only overwrites the link. No yield or allocation here. */
    palette_release(g_current_controller->actor->palette + 0x80);
    scene_trigger[16].active = 0;
    trigger_window.fade = 0;
    do {
        controller_wait(2);
    } while (trigger_window.fade < 256);
    trigger_window.fade = 1024;
    trigger_window.fade_step = 64;
    field_802F1A80 = 0;
    field_800EEC1C = 0;
    arena_rewind(particle_arena_payload);
    controller_exit_current();
}
