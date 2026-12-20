#include "audio_module.h"

int wess_acquire_event_stream(void)
{
    if (!field_800BCE0C) {
        field_800BCE18 = wess_open_rom_stream(field_800BCE04);
        if (!field_800BCE18) {
            wess_report_event_error(1);
            return 0;
        }
    }
    field_800BCE0C++;
    return 1;
}
