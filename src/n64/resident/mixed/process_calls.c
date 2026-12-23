#include "actors.h"
/* Each entry has its own frame, saved return and complete epilogue.
 * Identical call sequences still occupy separate addresses. */
extern byte *animation_select_stream(u16, short);
extern void controller_remove_masked(u16 type, u16 mask);
extern void controller_wait(int ticks);
extern void controller_exit_current(void);
extern void animation_play_phase(u16);
extern void special_try_slide(void);
extern void special_try_super_slide(void);
extern void special_transfer(int);
extern void reaction_hazard_hit(void);
extern void reaction_push_attacker_from_corner(int threshold);
extern void reaction_limit_hit_streak(int first, int second);
extern void reaction_preamble(int, int, int, int);
extern void reaction_block_silent(void);
extern void reaction_block_stun(int, int);
extern void fighter_get_up(int);
extern void fighter_play_landing_sound(void);
extern void animation_repeat_get_up_phase(u16, u16);
extern void reaction_freeze(void);
extern void reaction_push_corner_by_streak(int threshold);
extern void sfx_play_block(void);
extern void special_restart_by_index(int);
extern void wess_queue_event_resume(int);
extern void wess_queue_global_pause(int, int);
extern void wess_queue_global_resume(int);

void controller_remove_low_types(void) { controller_remove_masked(0, 0x8000); }
void process_exit_at_once(void) { controller_exit_current(); }
void input_press_bit_9(void) { controller_exit_current(); }
void input_second_press_start(void) { controller_exit_current(); }
void input_release_inventory(void) { controller_exit_current(); }
void special_ice_clone_entry(void) { special_restart_by_index(4); }
void throw_victim_get_up(void) { fighter_get_up(0x21); }
void animation_play_secondary_1(void)
{
    animation_select_stream(1, 1);
    animation_play_phase(2);
}

void animation_play_secondary_2(void)
{
    animation_select_stream(1, 2);
    animation_play_phase(2);
}

void animation_play_secondary_5(void)
{
    animation_select_stream(1, 5);
    animation_play_phase(2);
}

void special_polar_blast_unused(void) { special_transfer(1); }
void reaction_hazard_hit_process(void) { reaction_hazard_hit(); }
void reaction_limit_streak_6_4(void) { reaction_limit_hit_streak(6, 4); }
void reaction_limit_streak_5_3(void) { reaction_limit_hit_streak(5, 3); }
void reaction_push_corner_after_one_block(void) { reaction_push_corner_by_streak(1); }
void reaction_push_corner_after_one_hit(void) { reaction_push_attacker_from_corner(1); }
void reaction_block_with_sound(void)
{
    sfx_play_block();
    reaction_block_silent();
}

void reaction_block_shake_in_place(void)
{
    sfx_play_block();
    reaction_preamble(1, 0, 0, 0);
    reaction_block_stun(3, 2);
}

void reaction_freeze_by_clone(void) { reaction_freeze(); }
void reaction_push_corner_after_three_blocks(void) { reaction_push_corner_by_streak(3); }
void fighter_lie_still_then_get_up(void)
{
    fighter_play_landing_sound();
    animation_repeat_get_up_phase(3, 1);
    controller_wait(0x384);
    fighter_get_up(0x21);
}

void special_unused_entry(void) { controller_exit_current(); }
void audio_resume_event(int id) { wess_queue_event_resume(id); }
void audio_pause_all(void) { wess_queue_global_pause(1, 3); }
void audio_resume_all(void) { wess_queue_global_resume(1); }
void earth_boss_held_player_pose(void)
{
    animation_select_stream(1, 8);
    animation_play_phase(2);
}

extern void combo_scan_records(void *);
extern byte field_800B0FC8[], field_800B0FF8[], field_800B0F98[];
extern byte field_800B1028[], field_800B0F68[], field_800B0F0C[];
extern short special_lock;

void combo_scan_token_9_right(void) { combo_scan_records(field_800B0FC8); }
void combo_scan_token_8_left(void) { combo_scan_records(field_800B0FF8); }
void input_high_kick_press(void) { combo_scan_records(field_800B0F98); }

void input_high_punch_press(void)
{
    if (!special_lock) {
        special_try_super_slide();
        combo_scan_records(field_800B1028);
    }
}

void input_low_kick_press(void)
{
    special_try_slide();
    combo_scan_records(field_800B0F68);
    controller_exit_current();
}

void input_block_press(void)
{
    special_try_slide();
    special_try_super_slide();
    controller_exit_current();
}

void input_low_punch_press(void)
{
    if (!special_lock) {
        special_try_slide();
        special_try_super_slide();
        combo_scan_records(field_800B0F0C);
    }
}
