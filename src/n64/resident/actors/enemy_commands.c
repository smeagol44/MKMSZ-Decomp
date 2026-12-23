#include "action_calls.h"
#include "actor_slots.h"

extern int D_800B9BC0, D_800B9BC4, D_800B9BC8;
extern int D_800B9BD4, D_800B9BD8, enemy_reset_words[];
extern void enemy_state_reset(void);
extern int frame_hold_count, field_800A1690;
extern struct Pickup *field_800B9BDC;
extern int *enemy_command_script;
extern short enemy_command_signals;
extern int enemy_spawn_in_free_slot(short index, short kind);
extern int view_divisor, view_scale, view_offset, field_8009A948;
extern signed char field_802F60A0;

void enemy_command_interpret(void)
{
    SlotView *slot;
    int *p;
    int kind_high;
    int w, h;
    int left, right, top, bottom;
    int outer_left, outer_right, outer_top, outer_bottom;
    int inner_left, inner_right, inner_top, inner_bottom;
    short index, kind, amount, mode, delay;

    field_800A1690 = 0;
    delay = 0;
    while (frame_hold_count)
        controller_wait(2);
    for (;;) {
        controller_wait(1);
        w = view_scale * 160 / view_divisor;
        h = view_scale * 120 / view_divisor;
        p = enemy_command_script;
        left = view_offset - w;
        outer_left = left - 1000;
        top = field_8009A948 - h;
        outer_top = top - 400;
        right = view_offset + w;
        outer_right = right + 1000;
        bottom = field_8009A948 + h;
        outer_bottom = bottom + 400;
        inner_left = left - 40;
        inner_top = top - 40;
        inner_right = right + 40;
        inner_bottom = bottom + 40;
        enemy_state_reset();
        index = -1;
        while (*p != 0xFFFF) {
            field_800B9BDC = 0;
            switch (*p) {
            case 6:
                /* A masked-out record still consumes a slot. */
                p++;
                field_800A1690 = 0;
                index++;
                if (enemy_command_signals & *p)
                    goto decode;
                p += 7;
                break;
            case 9:
                /* This skip leaves the slot index unchanged. */
                if (field_802F60A0) {
                    p += 7;
                    break;
                }
                /* fall through */
            case 1:
                field_800B9BDC = (struct Pickup *)1;
                /* fall through */
            case 0:
                if (*p == 1)
                    field_800A1690 = 1;
                else
                    field_800A1690 = 0;
                index++;
            decode:
                D_800B9BC0 = *++p;
                D_800B9BC4 = *++p;
                D_800B9BC8 = *++p;
                kind = *++p;
                amount = *++p;
                mode = *++p;
                p++;
                /* Mode 2 ignores both bounds. Mode 1 ignores only the inner rectangle. */
                if (mode != 2) {
                    if (D_800B9BC0 < outer_left || D_800B9BC0 > outer_right ||
                        D_800B9BC4 < outer_top || D_800B9BC4 > outer_bottom ||
                        (mode != 1 && D_800B9BC0 > inner_left && D_800B9BC0 < inner_right &&
                         D_800B9BC4 > inner_top && D_800B9BC4 < inner_bottom)) {
                    reset:
                        enemy_state_reset();
                        break;
                    }
                }
                if (field_801AE720[index].value == -1) {
                    int limit = enemy_reset_words[0];
                    field_801AE720[index].value = amount;
                    field_801AE720[index].count = 0;
                    field_801AE720[index].delay = 0;
                    field_801AE720[index].limit = limit;
                } else {
                    field_801AE720[index].delay--;
                }
                /* The high half is prepared before the slot tests. */
                kind_high = (u32)kind << 16;
                slot = &field_801AE720[index];
                if (field_801AE720[index].value > 0 &&
                    (short)field_801AE720[index].count < field_801AE720[index].limit &&
                    field_801AE720[index].delay <= 0 && enemy_spawn_in_free_slot(index, kind_high >> 16)) {
                    slot->value = field_801AE720[index].value - 1;
                    slot->count = field_801AE720[index].count + 1;
                    field_801AE720[index].delay = delay;
                }
                goto reset;
            case 3:
                enemy_reset_words[0] = *++p;
                p++;
                break;
            case 2:
                enemy_reset_words[1] = *++p;
                p++;
                break;
            case 4:
                delay = *++p;
                p++;
                break;
            case 7:
                D_800B9BD4 = *++p;
                p++;
                break;
            case 8:
                p++;
                D_800B9BD8 = 1;
                break;
            default:
                return;
            }
        }
        controller_wait(2);
    }
}
