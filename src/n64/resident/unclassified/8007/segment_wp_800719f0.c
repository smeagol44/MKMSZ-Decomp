#include "actors.h"
typedef struct {
    byte pad0[0x6E0];
    int actor, stream, companion_texture, rope_cooldown, saved_entry, arg0, arg1;
    int args[8];
} SpawnCtl;
extern Controller *controller_find_masked(u16 id, u16 mask);
extern void controller_clone_alloc(u16 id, void (*entry)(void));
extern void D_80071B20(void);
extern SpawnCtl *D_802ECE20;
extern short D_800A5F50;
extern int D_800B9BC0;
extern int D_800B9BC4;
extern int D_800B9BC8;
extern int D_800B9BD4;
extern int D_800B9BD8;
extern int D_802ECD7C;

int enemy_spawn_in_free_slot(short a, short b)
{
    int i;
    u16 id;
    SpawnCtl *g;

    for (i = 0; i < D_800A5F50; i++) {
        if (controller_find_masked(i + 2, 0xFFFF))
            continue;
        id = i + 0x71;
        if (controller_find_masked(id, 0xFFFF))
            continue;
        g = D_802ECE20;
        g->arg0 = D_800B9BC8 << 8;
        g->actor = i + 0x21;
        g->arg1 = D_800B9BD8;
        g->args[0] = b;
        g->args[1] = a;
        g->args[2] = D_800B9BD4;
        g->stream = 0;
        g->args[6] = -D_800B9BC0 << 8;
        D_802ECD7C = g->args[7] = -D_800B9BC4 << 8;
        controller_clone_alloc(id, D_80071B20);
        return 1;
    }
    return 0;
}
