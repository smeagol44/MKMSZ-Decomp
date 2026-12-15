#include "actors.h"
typedef struct { u16 sequence; byte field2; signed char field3; byte pad[6]; } SoundRow;
extern SoundRow field_800A1730[];
extern u16 D_800A1730[];
extern void func_800008D4(void);
extern void func_800008DC(void);
extern void func_800649D8(int);

void func_80064D78(int slot) { int i = slot * 5; func_800008D4(); func_800008DC(); func_800649D8(((u16 *)field_800A1730)[i]); func_800008D4(); func_800008DC(); }
