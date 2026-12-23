#include "audio_frame.h"

extern AudioPlayer field_800BA4C0;
extern unsigned field_800BA4D4;
extern void *alGlobals;
extern int audio_wess_player_callback(void *context);
extern void alSynAddPlayer(void *, AudioPlayer *);

void audio_install_wess_player(void)
{
    field_800BA4C0.next = 0;
    field_800BA4C0.callback = audio_wess_player_callback;
    field_800BA4C0.field4 = field_800BA4D4;
    field_800BA4C0.context = 0;
    field_800BA4C0.sample = 0;
    alSynAddPlayer(alGlobals, &field_800BA4C0);
}
