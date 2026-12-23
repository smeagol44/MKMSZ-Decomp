#include "track_params.h"
#include "audio_edit.h"

extern unsigned char field_800A801B;
extern int wess_allocate_stub(int);
extern void wess_enter_critical(void), wess_leave_critical(void);
extern unsigned char *wess_decode_delta(unsigned char *, unsigned *);

/* Set up a slot whose tracks live in one caller-supplied or allocated
 * buffer. Return its one-based handle or zero.
 *
 * Two stock limits are kept as they are. The slot search runs to the
 * track count, and nothing compares the requested track counts with the
 * length of the slot's index list. No stock caller is known.
 * See docs/campaigns/omega/08/omega8-edit-space.md. */
int wess_create_edit_sequence(int buffer, unsigned stride, int size)
{
    unsigned char slotIndex, index, trackIndex, first, second, third, count;
    SequenceSlot *slot;
    SequenceTrack *track;
    unsigned *labels;
    unsigned char *stream, *indices;
    int i;
    int found;

    if (!wess_bank_loaded()) return 0;
    first = 0;
    second = 0;
    third = 0;
    found = 0;
    if (!buffer) {
        field_800A7FC0 = 1;
        field_800A7FC4 = wess_allocate_stub(size);
        if (!field_800A7FC4) return 0;
    } else {
        field_800A7FC0 = 0;
        field_800A7FC4 = buffer;
    }
    field_800A7FC8 = size;
    wess_enter_critical();
    count = field_800A801B;
    for (slotIndex = 0; slotIndex < count; slotIndex++)
        if (!sequence_state->slots[slotIndex].active) break;
    if (slotIndex == count) {
        wess_leave_critical();
        return 0;
    }
    slot = &sequence_state->slots[slotIndex];
    indices = slot->indices;
    for (trackIndex = 0; trackIndex < count; trackIndex++) {
        if (!(sequence_state->tracks + trackIndex)->active) {
            track = sequence_state->tracks + trackIndex;
            if (first < field_800A7FB4) {
                index = first++;
                track->kind = WESS_SFX;
                track->driver = WESS_DRIVER_N64;
                track->loadedLength = stride - field_800A7FB0 * 4;
                found = 1;
            } else if (second < field_800A7FB8) {
                index = second++ + field_800A7FB4;
                track->kind = WESS_MUSIC;
                track->driver = WESS_DRIVER_N64;
                track->loadedLength = stride - field_800A7FB0 * 4;
                found = 1;
            } else if (third < field_800A7FBC) {
                index = third++ + field_800A7FB4 + field_800A7FB8;
                track->kind = 2;
                track->driver = WESS_DRIVER_N64;
                track->loadedLength = size - (field_800A7FB4 + field_800A7FB8) * stride - field_800A7FB0 * 4;
                found = 1;
            } else break;
            indices[index] = trackIndex;
            track->slotIndex = slotIndex;
            track->patch = 0;
            track->level = 0x7F;
            track->pitchBend = 0;
            track->pan = 0x40;
            track->voiceCount = 0;
            track->pulsesPerBeat = 120;
            track->tempo = 120;
            track->step = wess_compute_track_step(wess_tick_rate(), track->pulsesPerBeat, track->tempo);
            track->fraction = 0;
            track->position = 0;
            track->labelCount = 0;
            track->stackTop = track->returnStack;
            track->streamLength = 2;
            stream = (unsigned char *)(index * stride + field_800A7FC4);
            track->loadedLabelCount = field_800A7FB0;
            labels = (unsigned *)stream;
            track->labels = labels;
            for (i = 0; i < track->loadedLabelCount; i++) *labels++ = 0;
            stream = (unsigned char *)(index * stride + field_800A7FC4 + field_800A7FB0 * 4);
            track->stream = stream;
            stream[0] = 0;
            stream[1] = WESS_END_TRACK;
            track->command = wess_decode_delta(track->stream, &track->delta);
            track->deferCleanup = 0;
            track->reserved = 1;
            track->stopped = 1;
            track->active = 1;
            track->hasLimit = 0;
            track->loop = 0;
            track->skipAdvance = 0;
            track->mask = 0;
            track->releaseOnKeyUp = 1;
            slot->trackCount++;
            sequence_state->activeTracks++;
        }
    }
    if (found) {
        slot->sequence = -1;
        slot->reserved = 1;
        slot->tag = 0;
        slot->status = 0;
        slot->field6 = 0x80;
        slot->field7 = 0x40;
        slot->active = 1;
        sequence_state->activeSlots++;
    }
    wess_leave_critical();
    if (found) return slotIndex + 1;
    return 0;
}
