#include "audio_tweaks.h"

/* Apply each selected setting. The flag word is re-read after each write. */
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

void audio_apply_settings(int *config)
{
    if (config[AUDIO_MASK] & AUDIO_SETTING(AUDIO_DMA_BLOCKS))
        field_800A7FF8 = config[AUDIO_DMA_BLOCKS];
    if (config[AUDIO_MASK] & AUDIO_SETTING(AUDIO_DMA_REQUESTS))
        field_800A7FFC = config[AUDIO_DMA_REQUESTS];
    if (config[AUDIO_MASK] & AUDIO_SETTING(AUDIO_BLOCK_BYTES))
        field_800A8000 = config[AUDIO_BLOCK_BYTES];
    if (config[AUDIO_MASK] & AUDIO_SETTING(AUDIO_PCM_RESERVE))
        field_800A8004 = config[AUDIO_PCM_RESERVE];
    if (config[AUDIO_MASK] & AUDIO_SETTING(AUDIO_FRAME_RETENTION))
        field_800A8008 = config[AUDIO_FRAME_RETENTION];
    if (config[AUDIO_MASK] & AUDIO_SETTING(AUDIO_VOICE_COUNT))
        wess_voice_limit = config[AUDIO_VOICE_COUNT];
    if (config[AUDIO_MASK] & AUDIO_SETTING(AUDIO_UPDATE_SLOTS))
        field_800A8010 = config[AUDIO_UPDATE_SLOTS];
    if (config[AUDIO_MASK] & AUDIO_SETTING(AUDIO_SLOT_COUNT))
        wess_slot_count = config[AUDIO_SLOT_COUNT];
    if (config[AUDIO_MASK] & AUDIO_SETTING(AUDIO_TRACK_COUNT))
        field_800A8018 = config[AUDIO_TRACK_COUNT];
    if (config[AUDIO_MASK] & AUDIO_SETTING(AUDIO_GATE_BYTES))
        field_800A801C = config[AUDIO_GATE_BYTES];
    if (config[AUDIO_MASK] & AUDIO_SETTING(AUDIO_COUNTER_BYTES))
        field_800A8020 = config[AUDIO_COUNTER_BYTES];
    if (config[AUDIO_MASK] & AUDIO_SETTING(AUDIO_MARKER_COUNT))
        wess_marker_count = config[AUDIO_MARKER_COUNT];
    if (config[AUDIO_MASK] & AUDIO_SETTING(AUDIO_INDEX_COUNT))
        field_800A8028 = config[AUDIO_INDEX_COUNT];
    if (config[AUDIO_MASK] & AUDIO_SETTING(AUDIO_STACK_WORDS))
        field_800A802C = config[AUDIO_STACK_WORDS];
}
