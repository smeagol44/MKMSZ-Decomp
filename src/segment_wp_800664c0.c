#include "action_calls.h"
typedef struct {
    byte pad0[0x2C];
    int field2C, field30;
    byte pad34[0x14];
} Rec48;
typedef struct { byte pad[0x78]; int field78; } Rec78;
extern Rec48 *field_80111FF8;
extern Rec78 *field_8010BCA0;
extern int field_8009A8D8;
extern short D_800C114E;
extern Controller *field_800C11CC;
extern Actor *field_802C1900;
extern void func_8006AFA4(void);
#define ABS(x) ((x) < 0 ? -(x) : (x))
int func_800664C0(void)
{
    if (field_8009A8D8) {
        if (ABS((field_802C1900->x >> 8) - field_80111FF8[D_800C114E].field2C) < 0xA6
            && field_80111FF8[D_800C114E].field30 > ((((field_8010BCA0->field78 * 0xE0) >> 8 << 8) + field_802C1900->y) >> 8) - 20) {
            install_action(field_800C11CC, func_8006AFA4);
            return 1;
        }
        return 0;
    }
    return 0;
}
