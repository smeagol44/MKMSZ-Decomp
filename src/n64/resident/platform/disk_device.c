#include "pi_device.h"

extern PiDevice field_802C1A10;

/* Describe the disk drive, set the timing of its bus domain and put it on
 * the device list. */
PiDevice *pi_open_disk(void)
{
    unsigned saved;

    field_802C1A10.type = PI_DEVICE_DISK;
    field_802C1A10.base = 0xA5000000;
    field_802C1A10.latency = 3;
    field_802C1A10.pulse = 6;
    field_802C1A10.page = 6;
    field_802C1A10.release = 2;
    field_802C1A10.domain = 1;
    PI_WORD(0xA4600024) = field_802C1A10.latency;
    PI_WORD(0xA4600028) = field_802C1A10.pulse;
    PI_WORD(0xA460002C) = field_802C1A10.page;
    PI_WORD(0xA4600030) = field_802C1A10.release;
    func_8008E4B0(&field_802C1A10.transfer, sizeof(field_802C1A10.transfer));
    saved = func_8008EAB0();
    field_802C1A10.next = field_800A8F9C;
    field_800A8F9C = &field_802C1A10;
    field_8010BCEC = &field_802C1A10;
    func_8008EAD0(saved);
    return &field_802C1A10;
}
