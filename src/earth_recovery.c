#include "action_calls.h"
#include "restart.h"

typedef struct {
    byte pad0[0x2C];
    int x, y;
    byte pad34[0x10];
    int frame;
} Pose;

extern short D_800C114E, field_802C184C;
extern Controller *field_800C11CC;
extern Pose *field_8010BCA0, *field_80111FF8;
extern Actor *field_802C1900;
extern byte *field_802E829C;
extern int func_800343E8(void);
extern void camera_shake_unit_amplitude(void);
extern void func_80064C18(int, int, int);
extern signed char func_80065200(int);
extern int func_800672B0(void);
extern void func_80067CD0(byte *, int);
extern void func_80068BB4(void), func_8006A548(void), func_8006A594(void);
extern void earth_boss_apply_damage(int), func_8006BCD0(void);

#define SWAP32(x) (((x) >> 24) | (((int)(x) >> 8) & 0xFF00) | (((x) << 8) & 0xFF0000) | ((x) << 24))
#define ABS(x) ((x) < 0 ? -(x) : (x))
#define SCALED(word) ((u32)((int)((u32)(word) * 0xE0) >> 8) << 8)

void func_8006B45C(void)
{
    int step = 0x6AA;
    int sound, frame;
    u32 *stream, word;

    if (field_802C184C) {
        if (func_80016008(500) == 0x8000)
            sound = 3;
        else
            sound = 4;
        func_80064C18(sound, 0, func_80065200(field_802C1900->x));
        func_80068BB4();
    } else {
        field_802C184C++;
        if ((func_800343E8() & 0xFFFF) == 0x4000)
            func_8006A548();
        earth_boss_apply_damage(5);
        field_800C11CC->action = 0x503;
        if (field_800C11CC->arg0 > 0)
            step = -0x6AA;
        func_80064C18(0x14, 0, func_80065200(field_802C1900->x));
        func_80064C18(0xAE, 6, func_80065200(field_802C1900->x));
        func_80067CD0(field_802E829C, 17);
        field_8010BCA0->frame = 0;
        stream = (u32 *)g_current_controller->stream;
        do {
            frame = func_800672B0();
            if ((frame == 15) | (frame == 35)) {
                g_current_controller->actor = (Actor *)1;
                g_current_controller->args[6] = 1;
                controller_clone_alloc(0x15, camera_shake_unit_amplitude);
                func_80064C18(0xBB, 0, func_80065200(field_802C1900->x));
                if (frame == 35)
                    g_current_controller->args[6] = 6;
                else
                    g_current_controller->args[6] = 11;
                controller_clone_alloc(0x15, func_8006BCD0);
                g_current_controller->actor = field_802C1900;
            }
            if (frame >= 5 &&
                (ABS(((field_802C1900->x + step) >> 8) - field_80111FF8[D_800C114E].x) > 0xA6 ||
                 field_80111FF8[D_800C114E].y <
                    ((int)(SCALED(field_8010BCA0[1].y) + field_802C1900->y) >> 8) - 20)) {
                int x = field_802C1900->x + step;
                if ((u32)x - 0x1B125B <= 0x83CA4)
                    field_802C1900->x = x;
            }
            controller_wait(2);
            word = stream[1];
        } while (frame < (int)(SWAP32(word) - 1));
    }
    RESUME_WITH_TARGET(func_8006A594);
}
