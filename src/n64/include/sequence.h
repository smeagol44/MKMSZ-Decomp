/* Stream commands index the driver table directly. Opcodes 19 and above
 * select a separate table starting at the marker handler. */
enum {
    WESS_POLL = 2,
    WESS_PATCH = 7,
    WESS_PITCH_BEND = 9,
    WESS_LEVEL = 12,
    WESS_PAN = 13,
    WESS_SUSTAIN = 14,
    WESS_NOTE_ON = 17,
    WESS_NOTE_OFF = 18,
    WESS_MARKER = 19,
    WESS_CALL_SEQUENCE = 26,
    WESS_END_SEQUENCE = 29,
    WESS_END_TRACK = 34,
    WESS_COMMAND_COUNT = 36
};

/* The event table and master-level handlers agree on both track kinds. */
enum { WESS_SFX = 0, WESS_MUSIC = 1 };

#define WESS_NO_TRACK 0xFF
#define WESS_DRIVER_N64 1

/* A decoded track has a 20-byte header, then word offsets relative to
 * stream, then the variable-length deltas and command bytes. */
typedef struct {
    unsigned char kind, control15;
    short patch, pitchBend;
    unsigned char level, pan, field8, mask;
    short pulsesPerBeat, tempo, labelCount;
    unsigned length;
} TrackHeader;

typedef struct {
    TrackHeader *header;
    unsigned *labels;
    unsigned char *stream;
} TrackEntry;

typedef struct {
    short count;
    unsigned char encoding, pad3;
    unsigned length, offset;
    TrackEntry *tracks;
} SequenceEntry;

/* Setup stores the target word without calling it or setting active. */
typedef struct {
    unsigned char active, key;
    short value;
    unsigned target;
} AudioMarker;

typedef struct {
    unsigned magic, version;
    unsigned char pad8[8], encoding, pad11[7];
    unsigned size, field1C;
    SequenceEntry *entries;
} SequenceTable;
/* IDO's big-endian bitfield layout gives active at bit 7 of byte 0.
 * The first word is tested as a whole. Flag updates use byte stores. */
typedef struct {
    unsigned active:1;
    unsigned reserved:1;
    unsigned pausePending:1;
    unsigned resumePending:1;
    unsigned stopPending:1;
    unsigned pad:3;
    unsigned char status;
    short sequence;
    unsigned char trackCount, running, field6, field7;
    /* Caller-supplied group key, distinct from the one-based slot handle. */
    int tag;
    unsigned char *indices;
    unsigned char *gates, *counters;
} SequenceSlot;

typedef struct {
    unsigned active:1;
    unsigned deferCleanup:1; /* Skip final track cleanup when the last voice leaves. */
    unsigned reserved:1;
    unsigned stopped:1;
    unsigned hasLimit:1;
    unsigned loop:1;
    unsigned skipAdvance:1; /* Suppress the normal post-command read. */
    unsigned releaseOnKeyUp:1;
    unsigned char index, slotIndex, kind;
    short patch, pitchBend;
    unsigned delta;
    unsigned char control15, level, pan, mask, driver, voiceCount, pad12[2];
    short pulsesPerBeat, tempo;
    short labelCount, loadedLabelCount;
    int step;
    unsigned fraction, elapsed;
    unsigned position, limit;
    unsigned char *stream;
    unsigned char *command;
    unsigned *labels;
    unsigned *returnStack, *stackTop, *stackEnd;
    unsigned streamLength, loadedLength;
} SequenceTrack;

typedef struct {
    int field0;
    short patchCount, pad6, subpatchCount, padA, waveformCount, padE, count10;
    unsigned char pad12[6];
    unsigned char *payload;
} SequenceBank;

typedef struct {
    unsigned char count, field1;
    short first;
} VoicePatch;

typedef struct {
    unsigned char priority, level;
    signed char pan;
    unsigned char field3, key;
    signed char fine;
    unsigned char low, high;
    signed char bendDown, bendUp;
    short waveform;
    unsigned short attackMs, decayMs, releaseMs;
    unsigned char attackLevel, decayLevel;
} VoiceSubpatch;

typedef struct VoiceWave {
    unsigned address, length;
    unsigned char kind, field9, padA[2];
    /* Bank setup saves the tuning word, then resolves loop and book addresses. */
    unsigned tuningOrLoop;
    int loopOrBook;
    unsigned tuningCents;
} VoiceWave;

typedef struct {
    unsigned active:1;
    unsigned releasing:1;
    unsigned attacking:1;
    unsigned pad:5;
    unsigned char driver, index, trackIndex;
    unsigned char priority, key, velocity, pendingRelease;
    VoiceSubpatch *subpatch;
    VoiceWave *wave;
    unsigned time;
} SequenceVoice;

typedef struct {
    volatile unsigned *elapsed;
    unsigned char activeSlots, activeTracks, activeVoices, voiceCount;
    /* Registration increases this count without setting the record active. */
    unsigned char pad8, markerCount, indexCount, wordsPerTrack;
    SequenceTable *table;
    AudioMarker *markers;
    SequenceBank *bank;
    SequenceSlot *slots;
    SequenceTrack *tracks;
    SequenceVoice *voices;
} SequenceState;
extern SequenceState *sequence_state;
extern SequenceState *wess_state(void);
extern int wess_claim_slot(SequenceEntry *, int, int, int, int);
extern unsigned char wess_slot_count_byte;
extern int wess_has_event(int id), wess_bank_loaded(void);

/* Callback offsets relative to the per-driver pointer, not the table base. */
typedef struct {
    void (*initialize)(SequenceState *);
    void (*shutdown)(SequenceState *);
    int pad8[3];
    void (*stopTrack)(SequenceTrack *);
    void (*muteVoices)(SequenceTrack *);
    void (*setPatch)(SequenceTrack *);
    int pad20;
    void (*setPitchBend)(SequenceTrack *);
    void (*command10)(SequenceTrack *);
    void (*command11)(SequenceTrack *);
    void (*setLevel)(SequenceTrack *);
    void (*setPan)(SequenceTrack *);
    void (*setSustain)(SequenceTrack *);
    void (*command15)(SequenceTrack *);
    void (*command16)(SequenceTrack *);
    void (*noteOn)(SequenceTrack *);
    void (*noteOff)(SequenceTrack *);
} TrackDriver;
/* Indexed track callbacks occupy slots 2 through 18. The state callbacks
 * in slots 0 and 1 use the named view and a different argument. */
typedef union {
    TrackDriver named;
    void (*commands[19])(SequenceTrack *);
} TrackDispatch;
extern TrackDriver *wess_drivers[];
extern int wess_slot_count;
extern void wess_set_mute_duration(int releaseMs);
extern int wess_mute_duration(void);
extern void wess_resume_track(SequenceTrack *track, SequenceSlot *slot);
extern void wess_pause_track(SequenceTrack *track, SequenceSlot *slot);
