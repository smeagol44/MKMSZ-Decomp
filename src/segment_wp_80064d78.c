#include "stage_sound.h"

extern void func_800008D4(void), func_800008DC(void);
extern void func_800649D8(int);
extern u16 D_800A1730[];

void sfx_stop_descriptor(int slot)
{
    /* Compute the halfword index before synchronization. The first
     * halfword of each ten-byte descriptor is its sequence ID. */
    int index = slot * (sizeof(SoundDescriptor) / sizeof(u16));
    func_800008D4();
    func_800008DC();
    func_800649D8(D_800A1730[index]);
    func_800008D4();
    func_800008DC();
}
