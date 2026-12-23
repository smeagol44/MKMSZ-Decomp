#include "projection.h"

#include "draw_queue.h"
#include "upload_queue.h"

extern int display_acquire_list(void);
extern int field_8009F6C8, field_8009F6D0[], field_8009F6CC, field_8009F6DC[];
extern int field_802C1AB4, field_800C1F70, field_8010BD18, field_802E82A4;
extern volatile int display_list_index;
extern DrawNode field_800C2950[][DRAW_NODES_PER_SLOT];
extern int view_focal_length;
extern byte *scene_tree;
extern Gfx field_800A5E40[], field_800A5F10[];
extern float view_frustum[4][4];
extern u32 field_802C1148[16], field_800C1160[16];

#define EMIT(a, b) { Gfx *cmd = D_802C18F0++; cmd->w0 = (a); cmd->w1 = (b); }
/* Adding the KSEG0 bit wraps the 32-bit address back to its physical offset. */
#define PHYS(addr) ((u32)(addr) + 0x80000000)

void draw_begin_frame(void)
{
    DrawNode *head;
    while (display_acquire_list()) {}
    upload_index = -1;
    draw_node_cursor = field_800C2950[display_list_index];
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
    draw_node_count = 0;
    EMIT(0xBA000C02u, field_8009F6D0[field_8009F6C8]);
    EMIT(0xBA000602u, field_8009F6DC[field_8009F6CC]);
    guFrustumF(view_frustum, -160.0f, 160.0f, -120.0f, 120.0f,
                  view_focal_length, 32767.0f, 1.0f);
    view_frustum[2][0] = -view_frustum[2][0];
    view_frustum[2][1] = -view_frustum[2][1];
    view_frustum[2][2] = -view_frustum[2][2];
    view_frustum[2][3] = -view_frustum[2][3];
    guMtxF2L(view_frustum, field_802C1148);
    EMIT(0x01030040, PHYS(field_802C1148));
    guMtxIdent(field_800C1160);
    EMIT(0x01020040, PHYS(field_800C1160));
    /* Clear the bucket heads only. The next global marks the exclusive end. */
    for (head = draw_buckets; (u32)head < (u32)&scene_tree; head++) {
        head->next = 0;
        head->texture = 0xFFFF;
    }
}
