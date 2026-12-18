typedef struct {
    unsigned char pad[0x20];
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
    unsigned char trackCount, running, pad6[2];
    int handle;
    unsigned char *indices;
    unsigned char pad10[8];
} SequenceSlot;

typedef struct {
    unsigned bit7:1;
    unsigned bit6:1;
    unsigned bit5:1;
    unsigned bit4:1;
    unsigned bit3:1;
    unsigned bit2:1;
    unsigned pad:2;
    unsigned char pad1[2], kind;
    short field4, field6;
    unsigned char pad8[5], level, fieldE, mask, driver, pad11[3];
    short factor, rate;
    unsigned char pad18[4];
    int step;
    unsigned char pad20[8];
    unsigned position, limit;
    int field30;
    unsigned char *command;
    unsigned char pad38[0x18];
} SequenceTrack;

typedef struct {
    unsigned char pad0[4], active, pad5[5], indexCount, padB;
    SequenceTable *table;
    unsigned char pad10[8];
    SequenceSlot *slots;
    SequenceTrack *tracks;
} SequenceState;
extern SequenceState *sequence_state;
extern int func_8007EC4C(unsigned char *, int, int, int, int);
extern unsigned char field_800A8017;
extern int func_8007DDAC(int id), func_8007DD88(void);

/* Callback offsets relative to the per-driver pointer, not the table base. */
typedef struct {
    int field0;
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
