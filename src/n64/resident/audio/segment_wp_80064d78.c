#include "stage_sound.h"

extern void critical_enter_stub(void), critical_leave_stub(void);
extern void audio_stop_event(int);
extern u16 D_800A1730[];

void sfx_stop_descriptor(int slot)
{
    /* Compute the halfword index before synchronization. The first
     * halfword of each ten-byte descriptor is its sequence ID. */
    int index = slot * (sizeof(SoundDescriptor) / sizeof(u16));
    critical_enter_stub();
    critical_leave_stub();
    audio_stop_event(D_800A1730[index]);
    critical_enter_stub();
    critical_leave_stub();
}
