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
    int field4;
    int handle;
    unsigned char padC[12];
} SequenceSlot;

typedef struct {
    unsigned char pad0[4], active, pad5[7];
    SequenceTable *table;
    unsigned char pad10[8];
    SequenceSlot *slots;
} SequenceState;
extern SequenceState *sequence_state;
extern int func_8007EC4C(unsigned char *, int, int, int, int);
extern unsigned char field_800A8017;
extern int func_8007DDAC(int id), func_8007DD88(void);
