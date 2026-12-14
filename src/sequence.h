typedef struct {
    unsigned char pad[0x20];
    unsigned char *entries;
} SequenceTable;
typedef struct {
    unsigned char pad[12];
    SequenceTable *table;
} SequenceState;
extern SequenceState *sequence_state;
extern void func_8007EC4C(unsigned char *, int, int, int, int);
