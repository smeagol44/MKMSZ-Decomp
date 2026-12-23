#include "audio_module.h"

int wess_measure_event_table(void *state, void *rom)
{
    int size = 0;

    field_800BCE04 = rom;
    field_800BCE00 = state;
    if (field_800BCE00) {
        if (!wess_acquire_event_stream()) {
            wess_report_event_error(1);
            return 0;
        }
        if (wess_seek_rom_stream(field_800BCE18, 0, 0)) {
            wess_report_event_error(3);
            return 0;
        }
        if (wess_read_rom_stream(&field_800BCDE0, sizeof(ModuleHeader), field_800BCE18) != sizeof(ModuleHeader)) {
            wess_report_event_error(2);
            return 0;
        }
        size = field_800BCDE0.size;
        wess_release_event_stream();
    }
    return size;
}
