#include "action_calls.h"

extern void draw_ui_text(byte *, int, int, int, byte *);
extern byte *field_800A1608, *field_800A160C;
extern byte field_800AD77C[], field_800AD784[], field_800B1E68[];

/* Leave leading positions untouched. The text calls skip them. */
#define WRITE_DIGITS(number, digits, skip) { \
    value = (number); \
    for (i = 0; i < 4; ++i) { \
        q = value / 10; \
        value -= q * 10; \
        if (!value && !q) \
            ++(skip); \
        else \
            (digits)[3 - i] = value + '0'; \
        value = q; \
    } \
}

void hud_show_combo_counters(void)
{
    int skip1 = 0, skip2 = 0;
    int x1 = -80, x2 = -97;
    int i, q, value;
    int y = 60;
    byte *digits1 = field_800AD77C, *digits2 = field_800AD784;

    WRITE_DIGITS(g_current_controller->args[7], digits1, skip1);
    WRITE_DIGITS(g_current_controller->args[6], digits2, skip2);

    /* The two conversion temporaries become the per-row X steps. */
    q = 6;
    value = 6;
    for (i = 0; i < 150; ++i) {
        if (i == 90) q = -8;
        if (i == 94) value = -8;
        x1 += q;
        x2 += value;
        if (x1 > 10) {
            x1 = 10;
            q = 0;
        }
        if (x2 > 17) {
            x2 = 17;
            value = 0;
        }
        draw_ui_text(field_800A1608, x1, y, 1, field_800B1E68);
        draw_ui_text(digits1 + skip1, x1 + 78, y, 1, field_800B1E68);
        draw_ui_text(field_800A160C, x2, y + 10, 1, field_800B1E68);
        draw_ui_text(digits2 + skip2, x2 + 71, y + 10, 1, field_800B1E68);
        controller_wait(1);
    }
    controller_exit_current();
}
