/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
#include "action_calls.h"
#include "restart.h"
extern void hit_spawn_blood(void);
extern void reaction_uppercut_launch(void);
extern void func_800572C4(Actor *);
extern void func_80057478(Actor *);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void func_8007CB84(Process *, ...);
extern u32 saved_entry_count;
extern void func_80053028(int, int, int, int);
extern void func_800532F8(void);
extern void reaction_held_stagger(void);
extern void func_800556A4(void);
extern void sfx_play_random_sound(int, int, int, signed char);
extern void reaction_heavy_launch(void);
extern void func_80052E88(void);
extern void reaction_long_launch(void);
extern void func_80055C60(void);

void func_800506A0(void)
{
    Actor *temp_v1;

    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->field63C->field78);
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    hit_spawn_blood();
    func_800572C4(g_current_controller->actor);
    func_80057478(g_current_controller->actor);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 0x800;
    RESUME_WITH_TARGET(reaction_uppercut_launch);
}

void func_80054C44(void)
{
    Actor *temp_v1;

    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->field63C->field78);
    sfx_play_random_kind_sound(2, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    hit_spawn_blood();
    func_800556A4();
    func_80053028(0, (int) func_800532F8, 2, 0);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 4;
    RESUME_WITH_TARGET(reaction_held_stagger);
}

void func_80054D6C(void)
{
    Actor *temp_v1;

    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->field63C->field78);
    sfx_play_random_kind_sound(2, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    hit_spawn_blood();
    func_800556A4();
    func_80053028(0, (int) func_800532F8, 2, 0);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 4;
    RESUME_WITH_TARGET(reaction_held_stagger);
}

void func_80054E94(void)
{
    Actor *temp_v1;

    if (g_current_controller->field63C->field78 == 0x1B) {
        sfx_play_random_sound(0x185, 3, 0, sfx_pan_from_view());
    } else {
        gameplay_sfx_wrapper(0x14, 0, (int) sfx_pan_from_view());
    }
    sfx_play_random_kind_sound(2, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    hit_spawn_blood();
    func_800556A4();
    func_80053028(0, (int) func_800532F8, 2, 0);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 4;
    RESUME_WITH_TARGET(reaction_held_stagger);
}

void func_8005507C(void)
{
    Actor *temp_v1;

    sfx_play_random_kind_sound(0xD, 3, 0, (int) sfx_pan_from_view(), (int) g_current_controller->field63C->field78);
    sfx_play_random_kind_sound(2, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    hit_spawn_blood();
    func_800556A4();
    func_80053028(0, (int) func_800532F8, 2, 0);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 4;
    RESUME_WITH_TARGET(reaction_heavy_launch);
}

void func_800551A4(void)
{
    Actor *temp_v1;

    if (g_current_controller->field63C->field78 == 0x1B) {
        sfx_play_random_sound(0x185, 3, 0, sfx_pan_from_view());
    } else {
        gameplay_sfx_wrapper(0x14, 0, (int) sfx_pan_from_view());
    }
    sfx_play_random_kind_sound(6, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->field78);
    hit_spawn_blood();
    func_800556A4();
    func_80053028(0, (int) func_800532F8, 2, (int) func_80052E88);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 4;
    RESUME_WITH_TARGET(reaction_heavy_launch);
}

void func_8005546C(void)
{

    RESUME(reaction_long_launch);
}

void func_800554F4(void)
{
    Actor *temp_v1;

    func_800572C4(g_current_controller->actor);
    func_80057478(g_current_controller->actor);
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 0x800;
    RESUME_WITH_TARGET(reaction_long_launch);
}

void func_80055BD8(void)
{

    RESUME(func_80055C60);
}
