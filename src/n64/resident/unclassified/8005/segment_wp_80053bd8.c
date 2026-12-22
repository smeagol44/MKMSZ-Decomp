#include "actors.h"
extern int fighter_is_low(void);
int func_80053BD8(void) { int r; if ((fighter_is_low() & 0xFFFF) == 0x8000) r = 6; else r = 12; return r; }
