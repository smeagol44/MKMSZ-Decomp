#include "draw_queue.h"
#include "upload_queue.h"

extern int display_acquire_list(void);
extern int field_8009F6C8, field_8009F6D0[], field_8009F6CC, field_8009F6DC[];
extern int field_802C1AB4, field_800C1F70, field_8010BD18, field_802E82A4;
extern volatile int D_80291C00;
extern DrawNode field_800C2950[][DRAW_NODES_PER_SLOT];
extern int field_800BF304;
extern byte *field_802E6E40;
extern Gfx field_800A5E40[], field_800A5F10[];
extern float field_802E7CE0[4][4];
extern u32 field_802C1148[16], field_800C1160[16];
extern void func_80089D20(float (*)[4], float, float, float, float, float, float, float);
extern void func_80089FA0(float (*)[4], u32 *);
extern void func_8008A130(u32 *);

#define EMIT(a, b) { Gfx *cmd = D_802C18F0++; cmd->w0 = (a); cmd->w1 = (b); }
/* Adding the KSEG0 bit wraps the 32-bit address back to its physical offset. */
#define PHYS(addr) ((u32)(addr) + 0x80000000)

void draw_begin_frame(void)
{
    DrawNode *head;
    while (display_acquire_list()) {}
    upload_index = -1;
    field_802C1BB8 = field_800C2950[D_80291C00];
    /* Invalidate the tile, palette, mode and combine caches. */
    field_802C1AB4 = -1;
    field_800C1F70 = -1;
    field_8010BD18 = -1;
    field_802E82A4 = -1;
    EMIT(0xBC000406, 0);
    EMIT(0xBC000006, 0);
    EMIT(0x06000000, PHYS(field_800A5E40));
    EMIT(0x06000000, PHYS(field_800A5F10));
    EMIT(0x06000000, PHYS(field_800A5E40));
    field_802E8234 = 0;
    EMIT(0xBA000C02u, field_8009F6D0[field_8009F6C8]);
    EMIT(0xBA000602u, field_8009F6DC[field_8009F6CC]);
    func_80089D20(field_802E7CE0, -160.0f, 160.0f, -120.0f, 120.0f,
                  field_800BF304, 32767.0f, 1.0f);
    field_802E7CE0[2][0] = -field_802E7CE0[2][0];
    field_802E7CE0[2][1] = -field_802E7CE0[2][1];
    field_802E7CE0[2][2] = -field_802E7CE0[2][2];
    field_802E7CE0[2][3] = -field_802E7CE0[2][3];
    func_80089FA0(field_802E7CE0, field_802C1148);
    EMIT(0x01030040, PHYS(field_802C1148));
    func_8008A130(field_800C1160);
    EMIT(0x01020040, PHYS(field_800C1160));
    /* Clear the bucket heads only. The next global marks the exclusive end. */
    for (head = field_802D0E40; (u32)head < (u32)&field_802E6E40; head++) {
        head->next = 0;
        head->texture = 0xFFFF;
    }
}
