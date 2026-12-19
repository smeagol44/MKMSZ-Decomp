#include "draw_queue.h"
#include "thread_setup.h"

typedef unsigned long long Ticks;
typedef struct { int id; int flag; } PakSlot;
typedef struct {
    Thread *readers, *writers;
    int valid, first, capacity;
    void **messages;
} Queue;
extern int D_80000300;
extern volatile int D_800EEC24, D_8010BD0C, D_80291C00, D_802E7298, D_802E7DAC, D_802ECCC0;
extern byte *field_80112014;
extern byte field_801AE420[], field_802C1970[], field_801AE688[];
extern void func_80000A70(void *), func_80000B20(void *), func_800012EC(void), func_800018C0(void *);
extern void func_8008ECA0(Queue *, void **, int);
extern void func_8008ABC0(Queue *, void *, u32);
extern void func_8008F450(int, Queue *, void *);
extern int func_8008F5C0(void *, Ticks, Ticks, Queue *, void *);
extern Ticks func_80098210(Ticks, Ticks);
extern Ticks field_800A8FC0;
extern Thread field_800B6048, field_800B7200;
extern int field_80111DC4;
/* 8008ECD0 sets the saved sp to stack_top - 16. Only these initial
 * windows are described, without assuming the full stack sizes. */
extern byte initial_frame_4[16], initial_frame_8[16];
extern void *field_80112018[], *field_801AE4C8[];
extern byte field_80291C20[], field_802C19A0[], field_80300000[];
extern PakSlot field_80111FE0[];

void func_8000060C(void)
{
    int i;
    for (i = 0; i < 2; i++) {
        field_802C1B38[i].dl = (Gfx *)(field_80291C20 + i * 0x17800);
        field_802C1B38[i].f4 = (int)field_80112014;
        field_802C1B38[i].active = 1;
    }
    for (i = 0; i < 2; i++) {
        field_80111FE0[i].id = (int)(field_80300000 + i * 0x25800);
        field_80111FE0[i].flag = 1;
    }

    D_80291C00 = -1;
    D_8010BD0C = -1;
    D_800EEC24 = -1;
    D_802E7DAC = -1;
    field_80111DC4 = -1;
    D_802E7298 = -1;
    D_802ECCC0 = -1;

    func_800018C0(field_801AE688);
    func_8008ECA0((Queue *)field_802C1970, field_801AE4C8, 32);
    func_8008F450(14, (Queue *)field_802C1970, (void *)5);
    func_8008F450(4, (Queue *)field_802C1970, (void *)1);
    func_8008F450(9, (Queue *)field_802C1970, (void *)2);
    func_8008ABC0((Queue *)field_802C1970, (void *)3, 1);

    func_8008ECD0(&field_800B6048, 4, func_80000A70, 0, initial_frame_4 + sizeof(initial_frame_4), 90);
    func_8008F660(&field_800B6048);
    if (D_80000300 == 0) {
        func_8008ECD0(&field_800B7200, 8, func_80000B20, 0, initial_frame_8 + sizeof(initial_frame_8), 85);
        func_8008F660(&field_800B7200);
        func_8008ECA0((Queue *)field_801AE420, field_80112018, 2);
        func_8008F5C0(field_802C19A0, 0, func_80098210(field_800A8FC0 * 16666, 1000000),
                      (Queue *)field_801AE420, 0);
    }
    func_800012EC();
}
