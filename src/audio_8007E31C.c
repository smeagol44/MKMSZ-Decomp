#include "audio_bank.h"

extern unsigned field_800B3D38[];
extern int field_800A7F90;
extern unsigned char *field_800A7F94;
extern unsigned field_800A7F98, field_800A7F9C;
extern void func_8007DFD4(void), func_8007DF84(void), func_80083C2C(void);
extern int func_80083C0C(int), func_8007DD64(void);
extern void func_8007DD18(unsigned char *, unsigned);
extern int func_80083BB4(unsigned char, void *, unsigned, void *, unsigned);

int func_8007E31C(void *rom, int buffer, int length)
{
    unsigned framePadding, copied;
    int i;
    unsigned cursor, size;
    int count;
    unsigned char *indices;

    if (field_800A7F88) func_8007DFD4();
    if (!buffer) {
        field_800A7F90 = 1;
        field_800A7F94 = (unsigned char *)func_80083C0C(length);
        if (!field_800A7F94) return field_800A7F88;
    } else {
        field_800A7F90 = 0;
        field_800A7F94 = (unsigned char *)buffer;
    }
    field_800A7F9C = length;
    func_8007DD18(field_800A7F94, field_800A7F9C);
    if (!func_8007DD64()) {
        func_8007DF84();
        return field_800A7F88;
    }
    if (!rom) {
        func_8007DF84();
        return field_800A7F88;
    }
    field_800A7F80 = func_80083DEC(rom);
    if (!field_800A7F80) {
        func_8007DCE0(1);
        func_8007DF84();
        return field_800A7F88;
    }
    sequence_state = &field_800BA528;
    sequence_state->voiceCount = field_800A800C;
    sequence_state->elapsed = &wess_elapsed;
    sequence_state->table = &field_800BA4E0;
    sequence_state->bank = &field_800BA508;
    if (func_80083E00(sequence_state->table, 0x20, field_800A7F80) != 0x20) {
        func_8007DCE0(2);
        func_8007DF84();
        return 0;
    }
    if (sequence_state->table->magic != field_800B3D38[0] || sequence_state->table->version != 2) {
        func_8007DF84();
        return 0;
    }
    if (func_80083E00(&field_800BA508, 0x18, field_800A7F80) != 0x18) {
        func_8007DCE0(2);
        func_8007DF84();
        return 0;
    }
    cursor = (unsigned)field_800A7F94;
    ALIGN_WORD(cursor);
    cursor += cursor & 4;
    sequence_state->bank->payload = (unsigned char *)cursor;
    cursor += sequence_state->table->size;
    if (!sequence_state->table->encoding) {
        size = sequence_state->table->size;
        copied = func_80083E00(sequence_state->bank->payload, size, field_800A7F80);
        if (size != copied) {
            func_8007DCE0(2);
            func_8007DF84();
            return 0;
        }
        func_80083E9C((int)field_800A7F80);
    } else {
        func_80083E9C((int)field_800A7F80);
        if (func_80083BB4(sequence_state->table->encoding, rom, 0x38,
                         sequence_state->bank->payload, sequence_state->table->size) < 0) return 0;
    }

    sequence_state->slots = (SequenceSlot *)cursor;
    cursor += field_800A8014 * sizeof(SequenceSlot);
    sequence_state->tracks = (SequenceTrack *)cursor;
    cursor += field_800A8018 * sizeof(SequenceTrack);
    sequence_state->voices = (SequenceVoice *)cursor;
    cursor += sequence_state->voiceCount * sizeof(SequenceVoice);
    for (i = 0; i < sequence_state->voiceCount; i++) {
        sequence_state->voices[i].driver = 1;
        sequence_state->voices[i].index = i;
    }
    sequence_state->field10 = (void *)cursor;
    cursor += field_800A8024 * 8;
    sequence_state->indexCount = field_800A8028;
    for (i = 0; i < (unsigned)field_800A8014; i++) {
        sequence_state->slots[i].data10 = (unsigned char *)cursor;
        cursor += field_800A801C;
        ALIGN_WORD(cursor);
        sequence_state->slots[i].data14 = (unsigned char *)cursor;
        cursor += field_800A8020;
        ALIGN_WORD(cursor);
        count = sequence_state->indexCount;
        sequence_state->slots[i].indices = (unsigned char *)cursor;
        indices = (unsigned char *)cursor;
        cursor += count;
        ALIGN_WORD(cursor);
        while (count--) *indices++ = 0xFF;
    }
    sequence_state->wordsPerTrack = field_800A802C;
    for (i = 0; i < (unsigned)field_800A8018; i++) {
        sequence_state->tracks[i].index = i;
        sequence_state->tracks[i].data = (unsigned *)cursor;
        cursor += sequence_state->wordsPerTrack * 4;
        sequence_state->tracks[i].end = (unsigned *)cursor;
    }
    ALIGN_WORD(cursor);
    field_800A7FD0[0]->initialize(sequence_state);
    field_800A7FD0[1]->initialize(sequence_state);
    field_800A7F98 = cursor;
    field_800A7F88 = 1;
    func_80083C2C();
    return 1;
}
