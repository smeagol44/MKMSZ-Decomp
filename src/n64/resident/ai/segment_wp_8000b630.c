#include "actors.h"
extern short difficulty;
extern int random_permille(int n);
extern int enemy_level_chance(u16 *table);
extern void enemy_count_repeated_action(u16 value);
extern u16 field_8009A850[];
extern u16 field_8009A864[];
extern u16 field_8009A878[];
void enemy_react_by_repetition(u16 value, Process *entries)
{
    int level = difficulty + g_current_controller->difficulty_bias;
    if (level >= 10) level = 9;
    if (level < 0) level = 0;
    enemy_count_repeated_action(value);
    if (g_current_controller->args[1] >= field_8009A878[level]) entries++;
    else if (random_permille(field_8009A864[level]) == 0x4000) {
        g_current_controller->args[6] = g_current_controller->field698;
        g_current_controller->args[7] = g_current_controller->field694;
        return;
    } else if ((u16)enemy_level_chance(field_8009A850) != 0x4000) entries++;
    (*entries)();
}
