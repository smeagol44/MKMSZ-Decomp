#include "actors.h"
extern byte field_800B1E20[], *field_800A6324, *field_800A6328;
extern char field_800A632C[], field_800A6334[];
extern int player_experience, stage_id;
extern short field_800A63FC[];
extern void draw_ui_text(byte *, int, int, int, byte *);
extern void draw_power_strip(int, int, int);
extern int text_width(signed char *, int);

#define WRITE_NUMBER(buffer) { \
    for (i = 0; i < 5; i++) { \
        int next = value / 10; \
        value %= 10; \
        if ((value == 0) & (next == 0)) break; \
        buffer[4 - i] = value + '0'; \
        value = next; \
    } \
}

/* Format current XP and the stage cap before the tier evaluator can
 * clamp global XP. Both numbers are right-aligned and zero shows as 0. */
void draw_experience_totals(void)
{
    int i;
    int value = player_experience;
    draw_ui_text(field_800A6324, 121, 163, 1, field_800B1E20);
    draw_ui_text(field_800A6328, 121, 173, 1, field_800B1E20);
    for (i = 0; i < 5; ++i) {
        field_800A632C[i] = ' ';
        field_800A6334[i] = ' ';
    }
    field_800A632C[4] = '0';
    field_800A6334[4] = '0';
    WRITE_NUMBER(field_800A632C);
    draw_ui_text((byte *)field_800A632C, 304 - text_width((signed char *)field_800A632C, 1),
                  163, 1, field_800B1E20);
    value = field_800A63FC[stage_id];
    WRITE_NUMBER(field_800A6334);
    draw_ui_text((byte *)field_800A6334, 304 - text_width((signed char *)field_800A6334, 1),
                  173, 1, field_800B1E20);
    draw_power_strip(player_experience, 119, 185);
}
