#include "actors.h"
extern Controller *func_80009D64(void);
int func_80009B84(void) {
    if (!func_80009D64()) return 0x8000;
    return 0x4000;
}
