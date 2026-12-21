#include "audio_module.h"

int wess_load_event_table(void *state, void *rom, int keepOpen, int entries, int capacity)
{
    int size = 0;
    unsigned length, copied;

    /* The stock loader receives capacity but trusts the module sizes. */
    field_800BCE20 = 0;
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
        field_800BCE08 = field_800BCDE0.count;
        size = field_800BCDE0.size;
        field_800BCE00->table->entries = (SequenceEntry *)entries;
        if (!field_800BCDE0.encoding) {
            length = field_800BCDE0.size;
            copied = wess_read_rom_stream(field_800BCE00->table->entries, length, field_800BCE18);
            if (length != copied) {
                wess_report_event_error(2);
                return 0;
            }
            field_800BCE1C = field_800BCDE0.size + sizeof(ModuleHeader);
        } else {
            if (wess_decode_block(field_800BCDE0.encoding, field_800BCE04, sizeof(ModuleHeader),
                             field_800BCE00->table->entries, field_800BCDE0.size) < 0) return 0;
            field_800BCE1C = field_800BCDE0.encodedSize + sizeof(ModuleHeader);
        }
        if (keepOpen != 1) wess_release_event_stream();
        field_800BCE20 = 1;
    }
    return size;
}
