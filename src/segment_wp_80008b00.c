#include "actors.h"
extern u16 field_802C19CE;
extern int field_8009A644[];
void func_80008B00(void)
{
    g_current_controller->field6BE &= ~1;
    field_802C19CE = 2;
    g_current_controller->field6BC |= field_8009A644[g_current_controller->actor->field78];
}
