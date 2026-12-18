#include "track_params.h"
extern void func_80083588(int, int, int, TrackChange);
#include "audio_read.h"

void func_80083528(void)
{
    int value1;
    int value2;
    int value3;
    TrackChange apply;

    func_800846D4(&value1, 4);
    func_800846D4(&value2, 4);
    func_800846D4(&value3, 4);
    func_800846D4(&apply, 4);
    func_80083588(value1, value2, value3, apply);
}
