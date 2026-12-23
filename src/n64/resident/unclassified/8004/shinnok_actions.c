#include "target_access.h"
#include "floor_search.h"
#include "action_calls.h"

extern FloorSearchRow *scene_floors;
extern u16 field_800A1028[];
extern int random_uniform(unsigned int n);
extern void shinnok_hover_step(int *speed, int target, int count);
extern void func_80047414(int a, int b);
extern void func_80047480(u32 a, u32 b);
extern void func_8004796C(void);
extern void func_8004851C(void);
extern int shinnok_turn_to_player(int arg0, int arg1);
extern void shinnok_adjust_distance(int arg0, int arg1);
extern void func_80048CF0(u32 a, u32 b);
extern void func_80047E10(void);

#define ABS(x) ((x) < 0 ? -(x) : (x))

void shinnok_decide(void)
{
    Actor *actor = g_current_controller->actor;
    int speed = -0x2800;
    int count = field_800A1028[difficulty];
    int floor = find_floor_by_span(48, actor->x >> 8, actor->y >> 8);
    int target, distance, i;

    /* The lookup can return -1. In that case the load still takes
     * place, at the target address 0xB4 bytes before the floor table. */
    floor = TARGET_AT(u32, scene_floors, (u32)floor * sizeof(FloorSearchRow) + 4) << 8;
    target = (u32)floor - 0x400;

    action_begin(actor);
    g_current_controller->airborne_ticks = 1;
    g_current_controller->field684 = 0;
    animation_select_stream(0, 0);
    g_current_controller->action = 0;
    func_80048CF0((u32)&speed, target);
    while (1) {
        /* The distance precedes movement and the optional response. */
        distance = ABS(actor->x - g_player_controller->actor->x) >> 8;
        shinnok_turn_to_player((int)&speed, target);
        animation_advance((byte *)actor);
        shinnok_hover_step(&speed, target, 3);
        if (g_current_controller->field684 == (Controller *)1) {
            if ((u32)random_uniform(1000) < 500)
                func_80047480((u32)&speed, target);
            g_current_controller->field684 = 0;
        }

        switch (random_uniform(9)) {
        case 1:
        case 2:
        case 3:
            if (distance < 250 || distance > 400)
                shinnok_adjust_distance((int)&speed, target);
            break;
        case 4:
        case 5:
            if (distance > 0 && distance < 240)
                func_8004796C();
            break;
        case 6:
            if (distance > 200 && distance < 600)
                func_80047E10();
            break;
        case 7:
            if (distance > 200 && distance < 600 && !controller_find_masked(0x800, 0xFFFF)) {
                func_80047414((int)&speed, target);
                func_8004851C();
            }
            break;
        case 8:
            if ((u32)random_uniform(1000) < 400)
                func_80048CF0((u32)&speed, target);
            break;
        default:
            i = 0;
            do {
                animation_advance((byte *)actor);
                shinnok_hover_step(&speed, target, 3);
                i++;
            } while (i < count && !g_current_controller->field684);
            break;
        }
    }
}
