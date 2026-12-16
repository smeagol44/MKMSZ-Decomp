#include "actors.h"

/* Partial view; no original name or subsystem role inferred. */
typedef struct {
    byte pad0[0x2B4];
    int field2B4, field2B8;
} View2B8;
extern View2B8 *field_802ECD70;
extern Actor *field_802C1900;
extern short D_802F1E40, D_802F1E42, D_802F1E44;
extern short D_802F1E92, D_802F1E94;
extern int bridge_802F1E64, D_802F1E74, D_802F1E78, D_802F1E7C;
/* The caller tests v0; the maintained callee currently has a void prototype.
 * This discrepancy requires a cross-unit ABI audit before promotion. */
extern int func_80064E90(int);
extern void gameplay_sfx_wrapper(int, int, int);
extern void func_80028564(void);

/* Convert a scaled 24.8 value to whole units, then back to 24.8. */
#define SCALE_WHOLE(n) ((int)((unsigned)((int)((unsigned)(n) * 112u) >> 8) << 8))

void func_8006D204(void)
{
    Actor *actor;
    View2B8 *view;
    Controller *c;
    int dx, bias, x;
    if (func_80064E90(0x211) != 3)
        gameplay_sfx_wrapper(0x211, 0, 0);
    actor = field_802C1900;
    D_802F1E40 = -190;
    D_802F1E42 = 90;
    D_802F1E92 = 50;
    D_802F1E94 = 54;
    D_802F1E44 = 0;
    bridge_802F1E64 = 7;
    if (actor->render & 0x10) {
        bias = -0xC800;
    } else {
        D_802F1E40 = 190;
        bias = 0x7800;
    }
    view = field_802ECD70;
    c = g_current_controller;
    actor = field_802C1900;
    /* Controller scratch slot 0x6F8 has a pointer view elsewhere. */
    c->records = (struct Pickup *)(SCALE_WHOLE(view->field2B8) + actor->y);
    dx = SCALE_WHOLE(view->field2B4);
    x = actor->x;
    if (actor->render & 0x10)
        x += dx;
    else
        x -= dx;
    D_802F1E74 = (x + bias) >> 8;
    view = field_802ECD70;
    actor = field_802C1900;
    D_802F1E7C = 0;
    bridge_802F1E64 = 7;
    D_802F1E78 = (SCALE_WHOLE(view->field2B8) + actor->y - 0x1200) >> 8;
    func_80028564();
}
