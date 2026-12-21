#include "audio_dma.h"
extern void func_8008E980(void *, unsigned);

unsigned audio_read_rom_blocking(unsigned address, void *dest, unsigned size)
{
    IoMesg request;
    void *message;

    if (!field_800A7F74) return 0;
    if (!size) return 0;
    func_8008E980(dest, size);
    func_8008E0E0(&request, 1, 0, address, dest, size, &field_800BA488);
    osRecvMesg(&field_800BA488, &message, 1);
    return size;
}
