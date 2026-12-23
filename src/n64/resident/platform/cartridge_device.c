#include "pi_device.h"

extern PiDevice field_802ECCD0;
extern int pi_read_word(unsigned offset, unsigned *out);

/* Describe the cartridge with the timing word at the start of its header
 * and put it on the device list. Later calls only return it. */
PiDevice *pi_open_cartridge(void)
{
    unsigned timing = 0;
    unsigned saved;

    if (field_802ECCD0.base == 0xB0000000)
        return &field_802ECCD0;
    field_802ECCD0.type = 0;
    field_802ECCD0.base = 0xB0000000;
    pi_read_word(0, &timing);
    field_802ECCD0.latency = timing;
    field_802ECCD0.pulse = timing >> 8;
    field_802ECCD0.page = timing >> 16 & 0xF;
    field_802ECCD0.release = timing >> 20 & 0xF;
    field_802ECCD0.domain = 0;
    func_8008E4B0(&field_802ECCD0.transfer, sizeof(field_802ECCD0.transfer));
    saved = func_8008EAB0();
    field_802ECCD0.next = field_800A8F9C;
    field_800A8F9C = &field_802ECCD0;
    func_8008EAD0(saved);
    return &field_802ECCD0;
}
