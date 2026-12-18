#include "actors.h"
extern byte field_800B1E20[], *field_800A6324, *field_800A6328;
extern char field_800A632C[], field_800A6334[];
extern int field_8011200C, stage_id;
extern short field_800A63FC[];
extern void func_80073E74(byte *, int, int, int, byte *);
extern void func_800750F0(int, int, int);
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

void func_80074D90(void)
{
    int i;
    int value = field_8011200C;
    func_80073E74(field_800A6324, 121, 163, 1, field_800B1E20);
    func_80073E74(field_800A6328, 121, 173, 1, field_800B1E20);
    for (i = 0; i < 5; ++i) {
        field_800A632C[i] = ' ';
        field_800A6334[i] = ' ';
    }
    field_800A632C[4] = '0';
    field_800A6334[4] = '0';
    WRITE_NUMBER(field_800A632C);
    func_80073E74((byte *)field_800A632C, 304 - text_width((signed char *)field_800A632C, 1),
                  163, 1, field_800B1E20);
    value = field_800A63FC[stage_id];
    WRITE_NUMBER(field_800A6334);
    func_80073E74((byte *)field_800A6334, 304 - text_width((signed char *)field_800A6334, 1),
                  173, 1, field_800B1E20);
    func_800750F0(field_8011200C, 119, 185);
}
