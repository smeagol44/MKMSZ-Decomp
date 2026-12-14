#include "actors.h"
/* Each entry has its own frame, saved return and complete epilogue.
 * Identical call sequences still occupy separate addresses. */
extern void func_80032FBC(int);

void func_8003CD84(void) { func_80032FBC(0x18); }
void func_8003CDA4(void) { func_80032FBC(0xA); }
void func_8003CDC4(void) { func_80032FBC(9); }
void func_8003CDE4(void) { func_80032FBC(8); }
void func_8003CE04(void) { func_80032FBC(7); }
void func_8003CE24(void) { func_80032FBC(6); }
void func_8003CE44(void) { func_80032FBC(4); }
void func_8003CE64(void) { func_80032FBC(3); }
void func_8003CE84(void) { func_80032FBC(2); }
void func_8003CEA4(void) { func_80032FBC(1); }
void func_8003CEC4(void) { func_80032FBC(0); }

extern void (*field_8009FB08[])(void);

void func_80032FBC(int index)
{
    if (!field_8009FB08[(unsigned short)index])
        for (;;) {}
    field_8009FB08[(unsigned short)index]();
}
