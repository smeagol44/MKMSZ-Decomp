#include "actors.h"
extern int func_80034A20(void);
int func_80053BD8(void) { int r; if ((func_80034A20() & 0xFFFF) == 0x8000) r = 6; else r = 12; return r; }
