/* Partial views shared by the triple updates and stage callbacks.
 * Include after actors.h. Arithmetic in the halfword arrays wraps at 16 bits. */
typedef struct {
    byte pad[8];
    u16 position[3], padE;
    u16 delta[3], pad16;
    short xyz[3], pad1E;
    u16 field20, field22;
} TripleView;

typedef struct {
    byte pad[0x18];
    short limits[3], pad1E, values[4], mode[3];
    byte pad2E[6];
    int field34;
    byte pad38[8];
    int field40;
} TripleSpec;

extern void func_8003A5F0(TripleView *, TripleSpec *);
