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

void func_80080A40(int id, int arg)
{
    func_8007EC4C(sequence_state->table->entries + id * 16, id, arg, 0, 0);
}
