#include "audio_tweaks.h"

/* The first destination word is cleared. The source spans the signed low-half boundary. */
extern int field_800A7FF8;
extern int field_800A7FFC;
extern int field_800A8000;
extern int field_800A8004;
extern int field_800A8008;
extern int wess_voice_limit;
extern int field_800A8010;
extern int wess_slot_count;
extern int field_800A8018;
extern int field_800A801C;
extern int field_800A8020;
extern int wess_marker_count;
extern int field_800A8028;
extern int field_800A802C;

void audio_read_settings(int *dest)
{
    dest[AUDIO_MASK] = 0;
    dest[AUDIO_DMA_BLOCKS] = field_800A7FF8;
    dest[AUDIO_DMA_REQUESTS] = field_800A7FFC;
    dest[AUDIO_BLOCK_BYTES] = field_800A8000;
    dest[AUDIO_PCM_RESERVE] = field_800A8004;
    dest[AUDIO_FRAME_RETENTION] = field_800A8008;
    dest[AUDIO_VOICE_COUNT] = wess_voice_limit;
    dest[AUDIO_UPDATE_SLOTS] = field_800A8010;
    dest[AUDIO_SLOT_COUNT] = wess_slot_count;
    dest[AUDIO_TRACK_COUNT] = field_800A8018;
    dest[AUDIO_GATE_BYTES] = field_800A801C;
    dest[AUDIO_COUNTER_BYTES] = field_800A8020;
    dest[AUDIO_MARKER_COUNT] = wess_marker_count;
    dest[AUDIO_INDEX_COUNT] = field_800A8028;
    dest[AUDIO_STACK_WORDS] = field_800A802C;
}
