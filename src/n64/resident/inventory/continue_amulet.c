#include "actors.h"

extern void controller_wait(int ticks);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern byte *animation_select_stream(u16 bank, short index);
extern int animation_advance(byte *);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char sfx_pan_from_view(void);
extern void func_802ED6FC(void);

/* Installed by the successful Shinnok amulet interaction. The final
 * call targets the Fortress overlay at the shared overlay address. */
void continue_amulet_take(void)
{
    Actor *actor = g_current_controller->actor;
    gameplay_sfx_wrapper(0x1D6, 0, sfx_pan_from_view());
    animation_select_stream(1, 8);
    while ((animation_advance((byte *)actor) & 3) != 2) {
        player_set_horizontal_velocity((byte *)actor, 0);
        controller_wait(13);
    }
    func_802ED6FC();
}
