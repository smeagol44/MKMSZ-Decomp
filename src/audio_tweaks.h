/* Word 0 selects which of the next fourteen words to apply.
 * The boot caller changes the values in place before submitting the mask. */
enum {
    AUDIO_MASK,
    AUDIO_DMA_BLOCKS,
    AUDIO_DMA_REQUESTS,
    AUDIO_BLOCK_BYTES,
    AUDIO_PCM_RESERVE,
    AUDIO_FRAME_RETENTION,
    AUDIO_VOICE_COUNT,
    AUDIO_UPDATE_SLOTS,
    AUDIO_SLOT_COUNT,
    AUDIO_TRACK_COUNT,
    AUDIO_GATE_BYTES,
    AUDIO_COUNTER_BYTES,
    AUDIO_MARKER_COUNT,
    AUDIO_INDEX_COUNT,
    AUDIO_STACK_WORDS
};

#define AUDIO_SETTING(word) (1 << ((word) - 1))
