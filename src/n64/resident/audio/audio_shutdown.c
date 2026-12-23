#include "sequence.h"

extern int field_800A7F88;
extern void wess_stop_all(void), wess_disable_playback(void), wess_release_owned_bank(void);

void wess_unload_bank(void)
{
    if (field_800A7F88) {
        wess_stop_all();
        wess_disable_playback();
        wess_drivers[0]->shutdown(sequence_state);
        wess_drivers[WESS_DRIVER_N64]->shutdown(sequence_state);
        wess_release_owned_bank();
        field_800A7F88 = 0;
    }
}
