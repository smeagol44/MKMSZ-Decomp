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
    unsigned char pad0[0x18];
    unsigned char *payload;
} SequenceBank;

typedef struct {
    unsigned char field0, driver, index, pad3[0x11];
} SequenceVoice;

typedef struct {
    volatile unsigned *elapsed;
    unsigned char active, activeTracks, pad6, voiceCount, pad8[2], indexCount, wordsPerTrack;
    SequenceTable *table;
    void *field10;
    SequenceBank *bank;
    SequenceSlot *slots;
    SequenceTrack *tracks;
    SequenceVoice *voices;
} SequenceState;
extern SequenceState *sequence_state;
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
    int pad28[2];
    void (*update)(SequenceTrack *);
    void (*command13)(SequenceTrack *);
    int pad38[3];
    void (*command17)(SequenceTrack *);
} TrackDriver;
extern TrackDriver *field_800A7FD0[];
extern int field_800A8014;
extern void func_800862C4(int value);
extern int func_800862D0(void);
extern void func_8007FF30(SequenceTrack *track, SequenceSlot *slot);
extern void func_8007FF80(SequenceTrack *track, SequenceSlot *slot);
