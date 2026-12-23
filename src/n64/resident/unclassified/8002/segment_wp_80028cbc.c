#include "actors.h"
extern void gameplay_sfx_wrapper(int, int, int);
extern int random_permille(int);
extern signed char sfx_pan_from_view(void);
void sfx_play_player_1b_or_1c(void)
{
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 0x1B : 0x1C, 0, sfx_pan_from_view());
}
