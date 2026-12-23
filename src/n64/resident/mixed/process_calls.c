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
extern void func_80053028(int, int, int, int);
extern void func_80053880(void);
extern void reaction_block_stun(int, int);
extern void fighter_get_up(int);
extern void fighter_play_landing_sound(void);
extern void func_8005480C(u16, u16);
extern void reaction_freeze(void);
extern void func_80055E54(int threshold);
extern void func_80057AD0(void);
extern void func_80059690(int);
extern void wess_queue_event_resume(int);
extern void wess_queue_global_pause(int, int);
extern void wess_queue_global_resume(int);

void controller_remove_low_types(void) { controller_remove_masked(0, 0x8000); }
void func_80014D10(void) { controller_exit_current(); }
void input_press_bit_9(void) { controller_exit_current(); }
void input_second_press_start(void) { controller_exit_current(); }
void input_release_inventory(void) { controller_exit_current(); }
void func_8003CF8C(void) { func_80059690(4); }
void func_8003D350(void) { fighter_get_up(0x21); }
void func_8003D814(void)
{
    animation_select_stream(1, 1);
    animation_play_phase(2);
}

void func_8003D840(void)
{
    animation_select_stream(1, 2);
    animation_play_phase(2);
}

void func_8003D8DC(void)
{
    animation_select_stream(1, 5);
    animation_play_phase(2);
}

void func_80049CDC(void) { special_transfer(1); }
void func_8004E8E4(void) { reaction_hazard_hit(); }
void func_80052D30(void) { reaction_limit_hit_streak(6, 4); }
void func_80052D54(void) { reaction_limit_hit_streak(5, 3); }
void func_80052E68(void) { func_80055E54(1); }
void func_80052E88(void) { reaction_push_attacker_from_corner(1); }
void func_80053858(void)
{
    func_80057AD0();
    func_80053880();
}

void func_80053948(void)
{
    func_80057AD0();
    func_80053028(1, 0, 0, 0);
    reaction_block_stun(3, 2);
}

void func_800557E0(void) { reaction_freeze(); }
void func_80055E34(void) { func_80055E54(3); }
void func_80055FE0(void)
{
    fighter_play_landing_sound();
    func_8005480C(3, 1);
    controller_wait(0x384);
    fighter_get_up(0x21);
}

void func_80059670(void) { controller_exit_current(); }
void audio_resume_event(int id) { wess_queue_event_resume(id); }
void audio_pause_all(void) { wess_queue_global_pause(1, 3); }
void audio_resume_all(void) { wess_queue_global_resume(1); }
void earth_boss_held_player_pose(void)
{
    animation_select_stream(1, 8);
    animation_play_phase(2);
}

extern void func_8004A0E0(void *);
extern byte field_800B0FC8[], field_800B0FF8[], field_800B0F98[];
extern byte field_800B1028[], field_800B0F68[], field_800B0F0C[];
extern short field_800BF308;

void func_8003C7F8(void) { func_8004A0E0(field_800B0FC8); }
void func_8003C820(void) { func_8004A0E0(field_800B0FF8); }
void input_high_kick_press(void) { func_8004A0E0(field_800B0F98); }

void input_high_punch_press(void)
{
    if (!field_800BF308) {
        special_try_super_slide();
        func_8004A0E0(field_800B1028);
    }
}

void input_low_kick_press(void)
{
    special_try_slide();
    func_8004A0E0(field_800B0F68);
    controller_exit_current();
}

void input_block_press(void)
{
    special_try_slide();
    special_try_super_slide();
    controller_exit_current();
}

void func_8003C9B4(void)
{
    if (!field_800BF308) {
        special_try_slide();
        special_try_super_slide();
        func_8004A0E0(field_800B0F0C);
    }
}
