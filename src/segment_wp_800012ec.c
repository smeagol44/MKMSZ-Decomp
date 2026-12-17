#include "actors.h"

typedef struct {
    float rate;
    int outputRate;
    int frameSize;
    void *heap;
    void *samples;
    int f14, f18, f1C;
} AudioConfig;

extern int D_80000300;
extern byte field_802ECCB0[];
extern byte D_80112020[];
extern byte D_00947C80[];
extern byte D_00976D40[];
extern byte D_009B0650[];
extern void func_800012CC(void);
extern void func_80088DB0(void *arena, u32 address, u32 length);
extern void func_80083B70(void (*callback)(void));
extern void func_8007DC28(int *dest);
extern void func_8007DA60(int *config);
extern void func_8007CCEC(AudioConfig *config);
extern int func_8007E050(void *);
extern int func_80088DF0(int, int, void *, int, int);
extern void func_8007E31C(void *, int, int);
extern void *func_8007DD54(void);
extern int func_80088500(void *, void *);
extern void func_800885C4(void *, void *, int, int, int);
extern void func_8007F548(void);

void func_800012EC(void)
{
    AudioConfig config;
    int synth[15];
    int size, count, table;

    func_80088DB0(field_802ECCB0, (u32)D_80112020, 0x9C400);
    func_80083B70(func_800012CC);
    func_8007DC28(synth);
    synth[4] = 0x140;
    synth[0] = 0x16B;
    synth[1] += 0x18;
    synth[2] += 0x30;
    synth[7] += 0x18;
    synth[9] += 0xF;
    synth[6] += 8;
    func_8007DA60(synth);
    if (D_80000300 == 0) config.rate = 50.0f;
    else config.rate = 60.0f;
    config.outputRate = 0x5622;
    config.frameSize = 0x1000;
    config.heap = field_802ECCB0;
    config.samples = D_009B0650;
    config.f14 = 0;
    config.f18 = 0;
    func_8007CCEC(&config);
    size = func_8007E050(D_00947C80);
    func_8007E31C(D_00947C80, func_80088DF0(0, 0, field_802ECCB0, 1, size), size);
    count = func_80088500(func_8007DD54(), D_00976D40);
    table = func_80088DF0(0, 0, field_802ECCB0, 1, count);
    func_800885C4(func_8007DD54(), D_00976D40, 0, table, count);
    func_8007F548();
}
