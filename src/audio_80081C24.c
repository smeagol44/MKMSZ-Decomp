#include "track_params.h"
extern void wess_play_handle_track_with_params(int, int, TrackParams *);

void wess_play_handle_track(int handle, int index)
{
    wess_play_handle_track_with_params(handle, index, 0);
}
