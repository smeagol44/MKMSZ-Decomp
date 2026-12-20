#include "actors.h"
#include "pad_query.h"

typedef struct {
    u16 button;
    signed char stick_x;
    signed char stick_y;
    byte errnum;
} ContPad;
typedef char check_pad_size[sizeof(ContPad) == 6 ? 1 : -1];

typedef struct {
    u16 mask;
    u16 bits;
} ButtonMap;

extern ContPad D_802C1950[4];
extern ButtonMap field_8009A5A8[];
extern int osRecvMesg(void *, void *, int);
extern void func_8008B220(void *);
extern void func_8008B2D0(void *);
extern int field_8009A5A0, field_802909D8;

/* Errors 4 and 8 retain the previous input. Only horizontal movement
 * affects the high-speed flag. GCC 2.7.2 recomputes the buffer address
 * with an inline function. Use a bare block in each frame because a
 * do-while wrapper changes scheduling too. Supply a plain pad lvalue. */
#define TRANSLATE_PAD(pad) {                                         \
    int i;                                                           \
    int mapped_buttons;                                              \
    if (((pad).errnum != 8) & ((pad).errnum != 4)) {                 \
        field_802909D8 = 0;                                          \
        mapped_buttons = 0;                                          \
        if ((pad).stick_x > 60) {                                    \
            field_802909D8 = 1;                                      \
            (pad).button |= 0x100;                                   \
        } else if ((pad).stick_x > 20) {                             \
            (pad).button |= 0x100;                                   \
        } else if ((pad).stick_x < -60) {                            \
            field_802909D8 = 1;                                      \
            (pad).button |= 0x200;                                   \
        } else if ((pad).stick_x < -20) {                            \
            (pad).button |= 0x200;                                   \
        }                                                            \
        if ((pad).stick_y > 20) {                                    \
            (pad).button |= 0x800;                                   \
        } else if ((pad).stick_y < -20) {                            \
            (pad).button |= 0x400;                                   \
        }                                                            \
        for (i = 0; i < 14; i++) {                                   \
            if (field_8009A5A8[i].mask & (pad).button)               \
                mapped_buttons |= field_8009A5A8[i].bits;            \
        }                                                            \
        field_8009A5A0 = mapped_buttons;                             \
    }                                                                \
}

int pad_read_mapped_buttons(void)
{
    osRecvMesg(&field_802E72A8, 0, 1);
    func_8008B2D0(D_802C1950);
    TRANSLATE_PAD(D_802C1950[0]);
    return field_8009A5A0;
}

int pad_poll_mapped_buttons(void)
{
    if (osRecvMesg(&field_802E72A8, 0, 0) == -1)
        return field_8009A5A0;
    func_8008B2D0(D_802C1950);
    func_8008B220(&field_802E72A8);
    TRANSLATE_PAD(D_802C1950[0]);
    return field_8009A5A0;
}
