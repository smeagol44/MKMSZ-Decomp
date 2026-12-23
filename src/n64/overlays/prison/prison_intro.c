#include "floor_search.h"
#include "action_calls.h"
extern int gameplay_hold;
extern byte *prison_intro_file;
extern void quan_chi_palette_attack(void), enemy_command_interpret(void);
extern void prison_player_jump_in(void), prison_run_opening_effect(void);
extern short g_stage_selector;
extern int palette_acquire(byte *, short, short);
extern void palette_release(short);

void prison_play_intro(void)
{
    short i;
    int palette;
    u32 *entry;
    /* GCC otherwise swaps the offset and the resource base. */
    register int palette_offset __asm__("$4") = 0x1CE3C;

    palette = palette_acquire(prison_intro_file + palette_offset, 256, 0);
    entry = (u32 *)prison_intro_file;
    /* Fresh Prison intro only. See the first-dispatch actor bound in
     * docs/campaigns/omega/10/omega10-prison.md. The selector writes +6E0. */
    actor_from_selector(entry, 0, (byte *)entry, 1);
    /* Reuse this word for the relative offset, as in pickup_manager. */
    entry = (u32 *)*entry;
    g_current_controller->stream = prison_intro_file + (u32)entry;
    g_current_controller->actor->texture_copy = 0x21;
    g_current_controller->actor->palette = palette - 0x80;
    g_current_controller->actor->render = 0x1050;
    g_current_controller->actor->flags = 0x12;
    g_current_controller->actor->kind = 0x1B;
    g_current_controller->actor->x = -0xA100;
    g_current_controller->actor->y = 0xC000;
    g_current_controller->floor_y = 0xC000;
    g_current_controller->actor->layer = 0;
    g_current_controller->actor->body_height = 0x6C;
    actor_sample_floor_y(g_current_controller->actor);
    actor_list_insert(g_current_controller->actor, &active_actors);
    animation_rate_init(3);
    controller_clone_alloc(0x15, prison_run_opening_effect);
    for (i = 0; i < 30; i++) {
        animation_rate_advance();
        controller_wait(2);
    }
    install_action(g_player_controller, prison_player_jump_in);
    for (i = 0; i < 30; i++) {
        animation_rate_advance();
        controller_wait(2);
    }
    quan_chi_palette_attack();
    actor_list_remove(g_current_controller->actor, &active_actors);
    palette_release(g_current_controller->actor->palette + 0x80);
    controller_clone_alloc(0x70, enemy_command_interpret);
    controller_wait(2);
    gameplay_hold = 0;
    g_stage_selector = 2;
    controller_exit_current();
}
