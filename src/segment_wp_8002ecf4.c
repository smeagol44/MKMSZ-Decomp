#include "actors.h"
extern int texture_acquire(short width, short height);
extern void func_80024650(Actor *, Actor **);
extern Controller *controller_clone_alloc(int type, Process entry);
extern void func_8002EF3C(void);
extern void func_80034658(void);
extern void func_8003BF4C(Actor *);
extern void *func_80070710(void *dest, int value, int count);
extern void func_80028EAC(void);
extern short field_800C11F8;
extern short field_801AE4C0;
extern u16 field_800BF2EE[];

void func_8002ECF4(void)
{
    int texture, y;
    Controller *clone, *pc;
    Actor *actor;
    u16 saved = g_current_controller->type;
    g_current_controller->type = 1;
    func_8002EF3C();
    g_current_controller->type = saved;
    clone = controller_clone_alloc(1, func_80028EAC);
    y = *(short *)&player_actor->y;
    g_player_controller = clone;
    clone->floor_y = y;
    texture = texture_acquire(0x20, 0x40);
    g_player_controller->actor = player_actor;
    *(int *)g_player_controller->pad6E8 = texture;
    func_80070710(&g_player_controller->input, 0, 0xA0);
    g_player_controller->floor_y = 0;
    if (field_800C11F8) {
        if (field_801AE4C0 > 0) g_player_controller->field654 = field_801AE4C0;
        else g_player_controller->field654 = 1;
        field_800C11F8 = 0;
    } else {
        g_player_controller->field654 = 0xA6;
    }
    g_player_controller->input = field_800BF2EE;
    func_80024650(player_actor, &active_actors);
    func_8003BF4C(player_actor);
    pc = g_player_controller;
    player_actor->field78 = 4;
    player_actor->field14 = 0;
    *(int *)player_actor->pad58 = 0;
    player_actor->phase = 0;
    player_actor->render |= 0x1000;
    pc->field656 = 0xA6;
    pc->field654 = 0xA6;
    func_80034658();
}
