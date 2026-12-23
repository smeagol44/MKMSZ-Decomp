#include "action_calls.h"
#include "texture_table.h"
extern int *stage_texture_group;
extern int *stage_texture_package;
extern void cycle_texture_frames(void);
extern int stage_id;

typedef struct { Process entry; int arg0; struct Pickup *records; u32 arg; } TextureProcessRow;

extern TextureProcessRow stage0_802F1850[];
extern TextureProcessRow stage4_802F23D0[];
extern TextureProcessRow stage8_802F23F0[];
extern TextureProcessRow stage3_802F599C[];

/* Same header offsets as the default process, 8001BC98. The producer
 * tests bit 0 alone for the halved width and both low bits otherwise.
 * Keep a1, a2 and v1 consistent across both inlined copies. With -g,
 * splitting the height load and product adds a nop in each copy. */
static __inline__ TextureHeader *next_frame(TextureHeader *p)
{
    register int width __asm__("$5") = p->width;
    register short *q __asm__("$6") = (short *)(p+1);
    int n;
    register int h __asm__("$3");
    n = p->flags;
    if (n) {
        width >>= 1;
        h = p->height; n = width * h;
        q += n >> 1;
        n &= 1;
    } else {
        h = p->height; n = width * h;
        q += n >> 1;
        n &= 3;
    }
    if (n) q++;
    return (TextureHeader *)q;
}

void launch_texture_groups(int offset)
{
    TextureHeader *p = (TextureHeader *)stage_texture_group;
    TextureHeader *start;
    int frame, group = 0, frame_count;
    int slot;
    Process entry;

    start = p;
    slot = p->slot;
    p = next_frame(p);
    frame = 1;
    do {
        frame_count = 1;
        while (frame < *stage_texture_package && slot == p->slot) {
            frame++;
            frame_count++;
            p = next_frame(p);
        }
        /* 8001BC98 reads the actor word as a frame count and args[6] as data. */
        g_current_controller->actor = (Actor *)frame_count;
        g_current_controller->args[6] = (u32)start;
        switch (stage_id) {
        case 3:
            g_current_controller->arg0 = stage3_802F599C[group].arg0;
            g_current_controller->arg1 = stage3_802F599C[group].records;
            g_current_controller->args[0] = stage3_802F599C[group].arg;
            entry = stage3_802F599C[group].entry;
            controller_clone_alloc(0x15, entry);
            break;
        case 4:
            g_current_controller->arg0 = stage4_802F23D0[group + (short)offset].arg0;
            g_current_controller->arg1 = stage4_802F23D0[group + (short)offset].records;
            g_current_controller->args[0] = stage4_802F23D0[group + (short)offset].arg;
            entry = stage4_802F23D0[group + (short)offset].entry;
            controller_clone_alloc(0x15, entry);
            break;
        case 8:
            if ((short)offset != 2) goto fallback;
            g_current_controller->arg0 = stage8_802F23F0[group].arg0;
            g_current_controller->arg1 = stage8_802F23F0[group].records;
            g_current_controller->args[0] = stage8_802F23F0[group].arg;
            entry = stage8_802F23F0[group].entry;
            controller_clone_alloc(0x15, entry);
            break;
        case 0:
            g_current_controller->arg0 = stage0_802F1850[group].arg0;
            g_current_controller->arg1 = stage0_802F1850[group].records;
            g_current_controller->args[0] = stage0_802F1850[group].arg;
            entry = stage0_802F1850[group].entry;
            controller_clone_alloc(0x15, entry);
            break;
        case 2:
            g_current_controller->actor = (Actor *)(frame_count - 1);
            entry = cycle_texture_frames;
            g_current_controller->arg0 = 4;
            controller_clone_alloc(0x15, entry);
            break;
        default:
        fallback:
            entry = cycle_texture_frames;
            g_current_controller->arg0 = 4;
            controller_clone_alloc(0x15, entry);
            break;
        }
        group++;
        slot = p->slot;
        start = p;
    } while (frame < *stage_texture_package);
}
