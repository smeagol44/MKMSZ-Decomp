#include "actors.h"
#include "restart.h"
typedef struct {
    u16 test, field2;
    Process entry;
} Decision;
extern Decision field_8009A810;
extern int enemy_level_chance(Decision *);
extern void func_800063A8(void), enemy_block(void);
void func_8000AC84(void)
{
    int x, px, dx;
    if ((u16)enemy_level_chance(&field_8009A810) == 0x4000) RESUME_WITH_TARGET(enemy_block);
    x = g_current_controller->actor->x >> 8;
    px = g_player_controller->actor->x >> 8;
    dx = x - px;
    if (dx >= 0) {
        if (dx < 66) goto close;
    } else if (px - x < 66) {
    close:
        RESUME_WITH_TARGET(func_800063A8);
        return;
    }
    RESUME_WITH_TARGET(enemy_block);
}
