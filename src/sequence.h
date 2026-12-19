typedef struct {
    unsigned magic, version;
    unsigned char pad8[8], encoding, pad11[7];
    unsigned size, field1C;
    unsigned char *entries;
} SequenceTable;
/* IDO's big-endian bitfield layout gives active at bit 7 of byte 0.
 * The first word is tested as a whole. Flag updates use byte stores. */
typedef struct {
    unsigned active:1;
    unsigned bit6:1;
    unsigned bit5:1;
    unsigned bit4:1;
    unsigned bit3:1;
    unsigned pad:3;
    unsigned char status;
    short sequence;
    unsigned char trackCount, running, field6, field7;
    int handle;
    unsigned char *indices;
    unsigned char *data10, *data14;
} SequenceSlot;

typedef struct {
    unsigned bit7:1;
    unsigned bit6:1;
    unsigned bit5:1;
    unsigned bit4:1;
    unsigned bit3:1;
    unsigned bit2:1;
    unsigned bit1:1;
    unsigned bit0:1;
    unsigned char index, slotIndex, kind;
    short field4, field6;
    unsigned delta;
    unsigned char fieldC, level, fieldE, mask, driver, field11, pad12[2];
    short factor, rate;
    short field18, field1A;
    int step;
    unsigned field20, field24;
    unsigned position, limit;
    unsigned char *field30;
    unsigned char *command;
    unsigned *field38;
    unsigned *data, *cursor, *end;
    unsigned field48, field4C;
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
    signed char field8, field9;
    short waveform;
    unsigned short fieldC, fieldE, release;
    unsigned char field12, field13;
} VoiceSubpatch;

typedef struct {
    unsigned address, length;
    unsigned char kind, field9, padA[2];
    unsigned fieldC;
    int field10;
    unsigned field14;
} VoiceWave;

typedef struct {
    unsigned active:1;
    unsigned releasing:1;
    unsigned bit5:1;
    unsigned pad:5;
    unsigned char driver, index, trackIndex;
    unsigned char priority, key, velocity, field7;
    VoiceSubpatch *subpatch;
    VoiceWave *wave;
    unsigned time;
} SequenceVoice;

typedef struct {
    volatile unsigned *elapsed;
    /* Byte 9 (pad8[1]) counts marker registrations. See audio_markers.h. */
    unsigned char active, activeTracks, activeVoices, voiceCount, pad8[2], indexCount, wordsPerTrack;
    SequenceTable *table;
    void *field10;
    SequenceBank *bank;
    SequenceSlot *slots;
    SequenceTrack *tracks;
    SequenceVoice *voices;
} SequenceState;
extern SequenceState *sequence_state;
extern SequenceState *func_8007DD54(void);
extern int func_8007EC4C(unsigned char *, int, int, int, int);
extern unsigned char field_800A8017;
extern int func_8007DDAC(int id), func_8007DD88(void);

/* Callback offsets relative to the per-driver pointer, not the table base. */
typedef struct {
    void (*initialize)(SequenceState *);
    void (*shutdown)(SequenceState *);
    int pad8[3];
    void (*dispatch)(SequenceTrack *);
    void (*pause)(SequenceTrack *);
    void (*command7)(SequenceTrack *);
    int pad20;
    void (*command9)(SequenceTrack *);
    void (*command10)(SequenceTrack *);
    void (*command11)(SequenceTrack *);
    void (*update)(SequenceTrack *);
    void (*command13)(SequenceTrack *);
    void (*command14)(SequenceTrack *);
    void (*command15)(SequenceTrack *);
    void (*command16)(SequenceTrack *);
    void (*command17)(SequenceTrack *);
    void (*command18)(SequenceTrack *);
} TrackDriver;
/* Indexed track callbacks occupy slots 2 through 18. The state callbacks
 * in slots 0 and 1 use the named view and a different argument. */
typedef union {
    TrackDriver named;
    void (*commands[19])(SequenceTrack *);
} TrackDispatch;
extern TrackDriver *field_800A7FD0[];
extern int field_800A8014;
extern void func_800862C4(int value);
extern int func_800862D0(void);
extern void func_8007FF30(SequenceTrack *track, SequenceSlot *slot);
extern void func_8007FF80(SequenceTrack *track, SequenceSlot *slot);
