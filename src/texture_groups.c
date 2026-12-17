#include "action_calls.h"
extern int *D_802C0F90;
extern int *field_802C1790;
extern void func_8001BC98(void);
extern int stage_id;

typedef struct { int mode; short width, height, slot; byte padA[2]; } Header;
typedef struct { Process entry; int arg0; struct Pickup *records; u32 arg; } Row;

extern Row stage0_802F1850[];
extern Row stage4_802F23D0[];
extern Row stage8_802F23F0[];
extern Row stage3_802F599C[];

/* Same header offsets as the default process, 8001BC98. The producer
 * tests bit 0 alone for the halved width and both low bits otherwise.
 * Keep a1, a2 and v1 consistent across both inlined copies. With -g,
 * splitting the height load and product adds a nop in each copy. */
static __inline__ Header *advance(Header *p)
{
    register int width __asm__("$5") = p->width;
    register short *q __asm__("$6") = (short *)(p+1);
    int n;
    register int h __asm__("$3");
    n = p->mode;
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
    return (Header *)q;
}

void func_80037CD0(int offset)
{
    Header *p = (Header *)D_802C0F90;
    Header *start;
    int i, j = 0, count;
    int id;
    Process entry;

    start = p;
    id = p->slot;
    p = advance(p);
    i = 1;
    do {
        count = 1;
        while (i < *field_802C1790 && id == p->slot) {
            i++;
            count++;
            p = advance(p);
        }
        /* 8001BC98 reads the actor word as a count and args[6] as data. */
        g_current_controller->actor = (Actor *)count;
        g_current_controller->args[6] = (u32)start;
        switch (stage_id) {
        case 3:
            g_current_controller->arg0 = stage3_802F599C[j].arg0;
            g_current_controller->records = stage3_802F599C[j].records;
            g_current_controller->args[0] = stage3_802F599C[j].arg;
            entry = stage3_802F599C[j].entry;
            controller_clone_alloc(0x15, entry);
            break;
        case 4:
            g_current_controller->arg0 = stage4_802F23D0[j + (short)offset].arg0;
            g_current_controller->records = stage4_802F23D0[j + (short)offset].records;
            g_current_controller->args[0] = stage4_802F23D0[j + (short)offset].arg;
            entry = stage4_802F23D0[j + (short)offset].entry;
            controller_clone_alloc(0x15, entry);
            break;
        case 8:
            if ((short)offset != 2) goto fallback;
            g_current_controller->arg0 = stage8_802F23F0[j].arg0;
            g_current_controller->records = stage8_802F23F0[j].records;
            g_current_controller->args[0] = stage8_802F23F0[j].arg;
            entry = stage8_802F23F0[j].entry;
            controller_clone_alloc(0x15, entry);
            break;
        case 0:
            g_current_controller->arg0 = stage0_802F1850[j].arg0;
            g_current_controller->records = stage0_802F1850[j].records;
            g_current_controller->args[0] = stage0_802F1850[j].arg;
            entry = stage0_802F1850[j].entry;
            controller_clone_alloc(0x15, entry);
            break;
        case 2:
            g_current_controller->actor = (Actor *)(count - 1);
            entry = func_8001BC98;
            g_current_controller->arg0 = 4;
            controller_clone_alloc(0x15, entry);
            break;
        default:
        fallback:
            entry = func_8001BC98;
            g_current_controller->arg0 = 4;
            controller_clone_alloc(0x15, entry);
            break;
        }
        j++;
        id = p->slot;
        start = p;
    } while (i < *field_802C1790);
}
