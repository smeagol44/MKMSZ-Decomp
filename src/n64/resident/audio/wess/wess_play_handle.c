#include "track_params.h"
extern void wess_play_handle_with_params(int, TrackParams *);

void wess_play_handle(int handle)
{
    wess_play_handle_with_params(handle, 0);
}
