#include "audio_message.h"
#include "track_params.h"

void func_80082F50(int id, int index, unsigned short value)
{
    func_800834BC(id, index, value, func_800829C0);
}

void func_80082F7C(int id, int index, unsigned char key, unsigned char velocity)
{
    func_80083C3C();
    func_800845D0(5);
    func_80084628(&id, 4);
    func_80084628(&index, 4);
    func_80084628(&key, 1);
    func_80084628(&velocity, 1);
    func_80083C7C();
}
