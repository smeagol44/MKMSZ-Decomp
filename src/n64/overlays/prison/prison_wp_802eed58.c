#include "action_calls.h"
typedef struct {
    byte pad0[0xC];
    int fieldC, field10, field14;
    byte pad18[0x14];
    int x, y, field34;
    byte pad38[0xC];
    int field44;
} Region;
extern Region *field_80111FF8;
extern int random_uniform(int);
extern short D_802F2448[];
extern int D_802F26E8[];
extern void D_802EEF04(void);
#define ABS(x) ((x) < 0 ? -(x) : (x))

void func_802EED58(void)
{
    int i;

    u16 action;


    for (i = 0; i < 7; i++) {
        D_802F26E8[i] = 0;
        field_80111FF8[D_802F2448[i]].field44 = 0;
        field_80111FF8[D_802F2448[i]].fieldC = field_80111FF8[D_802F2448[i]].x;
        field_80111FF8[D_802F2448[i]].field10 = field_80111FF8[D_802F2448[i]].y;
        field_80111FF8[D_802F2448[i]].field14 = field_80111FF8[D_802F2448[i]].field34;
    }
    for (;;) {
        controller_wait(6);
        i = random_uniform(6) - 1;
        g_current_controller->args[6] = i;
        if (D_802F26E8[i]) continue;
        if (ABS(field_80111FF8[D_802F2448[i]].x - (player_actor->x >> 8)) < 1000) {
            action = g_player_controller->action;
            if ((action != 0x502) & (action != 0x509))
                controller_clone_alloc(0x15, D_802EEF04);
        }
    }
}
