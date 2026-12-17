#include "actors.h"
extern int player_floor_test(void);
extern u16 func_8002B194(void);
extern u16 field_800C0938;
int func_80034888(short *out, int flags)
{
    *out = 0;
    if (field_800C0938) return 0x4000;
    if (g_current_controller == g_player_controller) return 0x4000;
    if (player_floor_test() == 0x8000) return 0x4000;
    if (g_current_controller->field63C->flags & 4) return 0x4000;
    if (func_8002B194() == 0x4000) return 0x4000;
    if (*g_current_controller->field640->input & 0x4000) {
        *out = 1;
        return 0x8000;
    }
    if (!(flags & 2)) return 0x8000;
    return 0x4000;
}
