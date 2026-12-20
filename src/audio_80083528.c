#include "track_params.h"
extern void wess_apply_track_change(int, int, int, TrackChange);
#include "audio_read.h"

void wess_receive_track_change(void)
{
    int handle;
    int index;
    int value;
    TrackChange apply;

    wess_read_payload(&handle, 4);
    wess_read_payload(&index, 4);
    wess_read_payload(&value, 4);
    wess_read_payload(&apply, 4);
    wess_apply_track_change(handle, index, value, apply);
}
