#include "track_params.h"
#include "audio_read.h"

void func_80080D8C(void)
{
    int handle;
    TrackParams params;

    func_800846D4(&handle, 4);
    func_800846D4(&params, sizeof(params));
    func_80080DC8(handle, &params);
}
