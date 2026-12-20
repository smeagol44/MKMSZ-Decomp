#include "actors.h"
void actor_list_remove(Actor *a, Actor **head);
void controller_exit_current(void);
void controller_wait(int ticks);
byte *animation_select_stream(u16 bank, short index);
void animation_play_phase(u16 ticks);
extern void func_80047160(u16, int, int, int, int, int *, int);
extern int func_8002BA04(int, int);
extern int animation_advance(byte *);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char func_80064FA4(void);
extern byte *field_800AF340[];

void func_8003E170(void)
{
    int texture;
    int i;

    func_80047160(g_current_controller->actor->field78, 0, 0x8C, 0, 0, &texture, 0x35E44);
    g_current_controller->actor->step = 0x7851;
    gameplay_sfx_wrapper(0xF1, 0, func_80064FA4());
    animation_select_stream(1, 3);
    animation_play_phase(3);
    for (i = 0; i < 3; i++) {
        animation_advance((byte *)g_current_controller->actor);
        controller_wait(4);
        if ((func_8002BA04(*(int *)(field_800AF340[g_current_controller->actor->field78] + 0x44), 0) & 0xFFFF) == 0x8000) {
            break;
        }
    }
    animation_play_phase(3);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}
