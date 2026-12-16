#include "actors.h"
extern short difficulty;
extern int func_80016008(int n);
extern int func_8000789C(u16 *table);
extern void func_8000B71C(u16 value);
extern u16 field_8009A850[];
extern u16 field_8009A864[];
extern u16 field_8009A878[];
void func_8000B630(u16 value, Process *entries)
{
    int level = difficulty + g_current_controller->field6D0;
    if (level >= 10) level = 9;
    if (level < 0) level = 0;
    func_8000B71C(value);
    if (g_current_controller->args[1] >= field_8009A878[level]) entries++;
    else if (func_80016008(field_8009A864[level]) == 0x4000) {
        g_current_controller->args[6] = g_current_controller->field698;
        g_current_controller->args[7] = g_current_controller->field694;
        return;
    } else if ((u16)func_8000789C(field_8009A850) != 0x4000) entries++;
    (*entries)();
}
