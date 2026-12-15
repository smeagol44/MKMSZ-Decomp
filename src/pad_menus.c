#include "action_calls.h"

/* Task 8B W4: pad-driven menu screens in the resident segment around
   80075000-80077400. Each screen loops on controller_wait, reads the pad word
   field_800BF2EE (rising edges against the previous frame), draws a backdrop
   of four func_80073CEC tiles and text lines through func_8001CA88, and
   reports the cursor to its controller (fields 0x6F4-0x6FC). What the screens
   are (options, code entry) is a hypothesis from their behaviour. */

extern short field_800A5FA4, field_800A5FA6;
extern signed char field_800A5FAF;
extern u16 field_800A5FAE;
extern volatile u16 field_800BF2EE[];
#define PAD field_800BF2EE[0]
extern byte field_800B15B0[], field_800B1D80[], field_800B20B4[], field_800B22B8[], field_800B273C[];
extern byte field_800AE9B8[], field_800AEA84[], field_800AEB34[], field_800AEB44[];
extern byte field_800AEB54[], field_800AEB60[], field_800AEB68[];
extern void func_8001CA88(byte *, int, int, int, byte *, int, int);
extern void func_80073CEC(byte *, int, int, int, int);
extern void func_800762BC(void);
extern void func_8007FA70(signed char), func_8007FCBC(signed char), func_8007FF14(signed char);
extern void func_80077BB8(int, int, int, int);

#define PRESSED(bit) ((PAD & (bit)) && !(prev & (bit)))

/* Cursor over four entries (0-3, Up/Down 0x4000/0x1000 edges). Button 2
   on entries 0-2 enters edit mode; edit mode changes field_800A5FA4 or
   field_800A5FA6 (0..99) while 0x2000/0x8000 is held, or toggles
   field_800A5FAE on their edges for entry 2. Button 2 on entry 3 or button 1
   leaves. Each frame forwards field_800A5FA6/field_800A5FA4 scaled by 127/100
   and field_800A5FAF to the audio setters 8007FCBC/8007FA70/8007FF14. */
void func_80076D74(Controller *self)
{
    int sel;
    int prev;
    int editing;
    byte *text;

    sel = 0;
    func_80073CEC(field_800B20B4, 0x3B6, 0, 0, 0);
    func_80073CEC(field_800B20B4, 0x3B7, 160, 0, 0);
    func_80073CEC(field_800B20B4, 0x3B8, 0, 120, 0);
    func_80073CEC(field_800B20B4, 0x3B9, 160, 120, 0);
    editing = 0;
    prev = -1;
    while ((PAD & 0x800) != 1) {
        func_8007FCBC(field_800A5FA6 * 127 / 100);
        func_8007FA70(field_800A5FA4 * 127 / 100);
        func_8007FF14(field_800A5FAF);
        func_800762BC();
        if (PRESSED(0x4000)) {
            if (sel < 3) {
                gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
                sel++;
            }
            editing = 0;
        }
        if (PRESSED(0x1000)) {
            if (sel > 0) {
                gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
                sel--;
            }
            editing = 0;
        }
        if (editing == 1) {
            if (PAD & 0x2000) {
                if (sel == 0) {
                    if (field_800A5FA4 < 99) {
                        field_800A5FA4++;
                    }
                } else if (sel == 1) {
                    if (field_800A5FA6 < 99) {
                        field_800A5FA6++;
                    }
                } else if (sel == 2) {
                    if (!(prev & 0x2000)) {
                        gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
                        field_800A5FAE ^= 1;
                    }
                }
            }
            if (PAD & 0x8000) {
                if (sel == 0) {
                    if (field_800A5FA4 > 0) {
                        field_800A5FA4--;
                    }
                } else if (sel == 1) {
                    if (field_800A5FA6 > 0) {
                        field_800A5FA6--;
                    }
                } else if (sel == 2) {
                    if (!(prev & 0x8000)) {
                        gameplay_sfx_wrapper(0x1FC, 0, 0x3F);
                        field_800A5FAE ^= 1;
                    }
                }
            }
        }
        if (PRESSED(1)) {
            gameplay_sfx_wrapper(0x1FD, 0, 0x3F);
            return;
        }
        if (PRESSED(2)) {
            gameplay_sfx_wrapper(0x1FD, 0, 0x3F);
            switch (sel) {
            case 0:
            case 1:
            case 2:
                editing = 1;
                break;
            default:
                return;
            }
        }
        func_80073CEC(field_800B1D80, 0x34, 110, 70, 0);
        func_80073CEC(field_800B1D80, 0x34, 110, 125, 0);
        func_80073CEC(field_800B20B4, 0x3B6, 0, 0, 0);
        func_80073CEC(field_800B20B4, 0x3B7, 160, 0, 0);
        func_80073CEC(field_800B20B4, 0x3B8, 0, 120, 0);
        func_80073CEC(field_800B20B4, 0x3B9, 160, 120, 0);
        func_8001CA88(field_800AEA84, 160, 20, 1, field_800B22B8, 0x320, 1);
        if (sel == 0 && editing) {
            func_8001CA88(field_800AEB34, 160, 50, 1, field_800B273C, 0x3DF, 1);
        } else {
            func_8001CA88(field_800AEB34, 160, 50, 1, field_800B15B0, 0x3DF, 1);
        }
        if (sel == 1 && editing) {
            func_8001CA88(field_800AEB44, 160, 95, 1, field_800B273C, 0x3DF, 1);
        } else {
            func_8001CA88(field_800AEB44, 160, 95, 1, field_800B15B0, 0x3DF, 1);
        }
        if (sel == 2 && editing) {
            func_8001CA88(field_800AEB54, 160, 150, 1, field_800B273C, 0x3DF, 1);
        } else {
            func_8001CA88(field_800AEB54, 160, 150, 1, field_800B15B0, 0x3DF, 1);
        }
        text = field_800AEB68;
        if ((short)field_800A5FAE == 1) {
            text = field_800AEB60;
        }
        func_8001CA88(text, 160, 170, 1, field_800B15B0, 0x3DF, 1);
        func_8001CA88(field_800AE9B8, 160, 210, 1, field_800B15B0, 0x3DF, 1);
        func_80077BB8(111, 71, field_800A5FA4, 4);
        func_80077BB8(111, 126, field_800A5FA6, 4);
        self->arg0 = sel;
        self->records = (struct Pickup *)1;
        self->args[0] = 1;
        prev = PAD;
        controller_wait(1);
    }
}
