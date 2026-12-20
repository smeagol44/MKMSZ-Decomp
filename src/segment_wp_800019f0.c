#include "actors.h"
#include "pad_query.h"

typedef struct {
    u16 button;
    signed char stick_x;
    signed char stick_y;
    byte errnum;
} ContPad;

typedef struct {
    u16 mask;
    u16 bits;
} ButtonMap;

extern ContPad D_802C1950;
extern ButtonMap field_8009A5A8[];
extern int osRecvMesg(void *, void *, int);
extern void func_8008B2D0(void *);
extern int field_8009A5A0, field_802909D8;

/* Error codes 4 and 8 retain the last translated input. Stick thresholds
 * are strict and the high-speed flag is horizontal only. */
int pad_read_mapped_buttons(void)
{
    int i;
    int mapped_buttons;

    osRecvMesg(&field_802E72A8, 0, 1);
    func_8008B2D0(&D_802C1950);
    if ((D_802C1950.errnum != 8) & (D_802C1950.errnum != 4)) {
        field_802909D8 = 0;
        mapped_buttons = 0;
        if (D_802C1950.stick_x > 60) {
            field_802909D8 = 1;
            D_802C1950.button |= 0x100;
        } else if (D_802C1950.stick_x > 20) {
            D_802C1950.button |= 0x100;
        } else if (D_802C1950.stick_x < -60) {
            field_802909D8 = 1;
            D_802C1950.button |= 0x200;
        } else if (D_802C1950.stick_x < -20) {
            D_802C1950.button |= 0x200;
        }
        if (D_802C1950.stick_y > 20) {
            D_802C1950.button |= 0x800;
        } else if (D_802C1950.stick_y < -20) {
            D_802C1950.button |= 0x400;
        }
        for (i = 0; i < 14; i++) {
            if (field_8009A5A8[i].mask & D_802C1950.button)
                mapped_buttons |= field_8009A5A8[i].bits;
        }
        field_8009A5A0 = mapped_buttons;
    }
    return field_8009A5A0;
}
