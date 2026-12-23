#include "audio_decode.h"
#include "audio_bank.h"

extern unsigned field_800B3D38[];
extern int field_800A7F90;
extern unsigned char *field_800A7F94;
extern unsigned field_800A7F98, field_800A7F9C;
extern void wess_unload_bank(void), wess_release_owned_bank(void), wess_enable_playback(void);
extern int wess_allocate_stub(int), wess_system_ready(void);
extern void wess_zero_workspace(unsigned char *, unsigned);

int wess_load_bank(void *rom, int buffer, int length)
{
    unsigned framePadding, copied;
    int i;
    unsigned cursor, size;
    int count;
    unsigned char *indices;

    if (field_800A7F88) wess_unload_bank();
    if (!buffer) {
        field_800A7F90 = 1;
        field_800A7F94 = (unsigned char *)wess_allocate_stub(length);
        if (!field_800A7F94) return field_800A7F88;
    } else {
        field_800A7F90 = 0;
        field_800A7F94 = (unsigned char *)buffer;
    }
    field_800A7F9C = length;
    wess_zero_workspace(field_800A7F94, field_800A7F9C);
    if (!wess_system_ready()) {
        wess_release_owned_bank();
        return field_800A7F88;
    }
    if (!rom) {
        wess_release_owned_bank();
        return field_800A7F88;
    }
    field_800A7F80 = wess_open_rom_stream(rom);
    if (!field_800A7F80) {
        wess_report_bank_error(1);
        wess_release_owned_bank();
        return field_800A7F88;
    }
    sequence_state = &field_800BA528;
    sequence_state->voiceCount = wess_voice_limit;
    sequence_state->elapsed = &wess_elapsed;
    sequence_state->table = &field_800BA4E0;
    sequence_state->bank = &field_800BA508;
    if (wess_read_rom_stream(sequence_state->table, 0x20, field_800A7F80) != 0x20) {
        wess_report_bank_error(2);
        wess_release_owned_bank();
        return 0;
    }
    if (sequence_state->table->magic != field_800B3D38[0] || sequence_state->table->version != 2) {
        wess_release_owned_bank();
        return 0;
    }
    if (wess_read_rom_stream(&field_800BA508, 0x18, field_800A7F80) != 0x18) {
        wess_report_bank_error(2);
        wess_release_owned_bank();
        return 0;
    }
    cursor = (unsigned)field_800A7F94;
    ALIGN_WORD(cursor);
    cursor += cursor & 4;
    sequence_state->bank->payload = (unsigned char *)cursor;
    cursor += sequence_state->table->size;
    if (!sequence_state->table->encoding) {
        size = sequence_state->table->size;
        copied = wess_read_rom_stream(sequence_state->bank->payload, size, field_800A7F80);
        if (size != copied) {
            wess_report_bank_error(2);
            wess_release_owned_bank();
            return 0;
        }
        wess_close_stream_stub((int)field_800A7F80);
    } else {
        wess_close_stream_stub((int)field_800A7F80);
        if (wess_decode_block(sequence_state->table->encoding, rom, 0x38,
                         sequence_state->bank->payload, sequence_state->table->size) < 0) return 0;
    }

    sequence_state->slots = (SequenceSlot *)cursor;
    cursor += wess_slot_count * sizeof(SequenceSlot);
    sequence_state->tracks = (SequenceTrack *)cursor;
    cursor += field_800A8018 * sizeof(SequenceTrack);
    sequence_state->voices = (SequenceVoice *)cursor;
    cursor += sequence_state->voiceCount * sizeof(SequenceVoice);
    for (i = 0; i < sequence_state->voiceCount; i++) {
        sequence_state->voices[i].driver = WESS_DRIVER_N64;
        sequence_state->voices[i].index = i;
    }
    sequence_state->markers = (AudioMarker *)cursor;
    cursor += wess_marker_count * sizeof(AudioMarker);
    sequence_state->indexCount = field_800A8028;
    for (i = 0; i < (unsigned)wess_slot_count; i++) {
        sequence_state->slots[i].gates = (unsigned char *)cursor;
        cursor += field_800A801C;
        ALIGN_WORD(cursor);
        sequence_state->slots[i].counters = (unsigned char *)cursor;
        cursor += field_800A8020;
        ALIGN_WORD(cursor);
        count = sequence_state->indexCount;
        sequence_state->slots[i].indices = (unsigned char *)cursor;
        indices = (unsigned char *)cursor;
        cursor += count;
        ALIGN_WORD(cursor);
        while (count--) *indices++ = WESS_NO_TRACK;
    }
    sequence_state->wordsPerTrack = field_800A802C;
    for (i = 0; i < (unsigned)field_800A8018; i++) {
        sequence_state->tracks[i].index = i;
        sequence_state->tracks[i].returnStack = (unsigned *)cursor;
        cursor += sequence_state->wordsPerTrack * 4;
        sequence_state->tracks[i].stackEnd = (unsigned *)cursor;
    }
    ALIGN_WORD(cursor);
    wess_drivers[0]->initialize(sequence_state);
    wess_drivers[WESS_DRIVER_N64]->initialize(sequence_state);
    field_800A7F98 = cursor;
    field_800A7F88 = 1;
    wess_enable_playback();
    return 1;
}
