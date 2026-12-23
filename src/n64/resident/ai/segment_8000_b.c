/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
#include "action_calls.h"
extern void enemy_poll_until_no(int, int *);
extern void func_80009B84(void);
extern void func_80007A4C(int);
extern void fighter_enter_block(void);
extern void enemy_wait_until_yes(int, int *);
extern void func_800080A4(void);
extern void enemy_pursue(void);
extern void func_800062C0(void);
extern void player_enter_crouch(void);

void func_8000604C(void)
{
    enemy_poll_until_no(0x50, &func_80009B84);
}

void func_80008394(void)
{
    if (g_current_controller->trait_flags & 0x80)
{
        func_80007A4C(5);
    } else {
        enemy_poll_until_no(0x30, &func_80009B84);
        fighter_enter_block();
        enemy_wait_until_yes(0x50, &func_80009B84);
    }
    enemy_end_action();
}

void func_800095BC(void)
{
    func_800080A4();
    enemy_poll_until_no(0x30, &func_80009B84);
    enemy_pursue();
}

void func_80009B44(void)
{
    player_enter_crouch();
    func_80009BB4();
    enemy_wait_until_yes(0x50, &func_80009B84);
    func_800062C0();
}
