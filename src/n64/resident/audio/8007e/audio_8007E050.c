#include "audio_bank.h"
extern unsigned field_800B3D30[];

int wess_measure_bank(void *rom)
{
    unsigned i, size;

    if (!rom) return 0;
    field_800A7F80 = wess_open_rom_stream(rom);
    if (!field_800A7F80) {
        wess_report_bank_error(1);
        return field_800A7F88;
    }
    sequence_state = &field_800BA528;
    sequence_state->voiceCount = wess_voice_limit;
    sequence_state->elapsed = &wess_elapsed;
    sequence_state->table = &field_800BA4E0;
    sequence_state->bank = &field_800BA508;
    if (wess_read_rom_stream(sequence_state->table, 0x20, field_800A7F80) != 0x20) {
        wess_report_bank_error(2);
        return 0;
    }
    if (sequence_state->table->magic != field_800B3D30[0] || sequence_state->table->version != 2) {
        return 0;
    }
    if (wess_read_rom_stream(&field_800BA508, 0x18, field_800A7F80) != 0x18) {
        wess_report_bank_error(2);
        return 0;
    }
    wess_close_stream_stub((int)field_800A7F80);

    /* During sizing, pointer fields contain offsets from a zero base. */
    sequence_state->bank->payload = (unsigned char *)8;
    size = sequence_state->table->size + 8;
    sequence_state->slots = (SequenceSlot *)size;
    size += wess_slot_count * sizeof(SequenceSlot);
    sequence_state->tracks = (SequenceTrack *)size;
    size += field_800A8018 * sizeof(SequenceTrack);
    sequence_state->voices = (SequenceVoice *)size;
    size += sequence_state->voiceCount * sizeof(SequenceVoice);
    sequence_state->markers = (AudioMarker *)size;
    size += wess_marker_count * sizeof(AudioMarker);
    sequence_state->indexCount = field_800A8028;
    for (i = 0; i < (unsigned)wess_slot_count; i++) {
        size += field_800A801C;
        ALIGN_WORD(size);
        size += field_800A8020;
        ALIGN_WORD(size);
        size += sequence_state->indexCount;
        ALIGN_WORD(size);
    }
    sequence_state->wordsPerTrack = field_800A802C;
    for (i = 0; i < (unsigned)field_800A8018; i++) {
        size += sequence_state->wordsPerTrack * 4;
    }
    ALIGN_WORD(size);
    return size;
}
