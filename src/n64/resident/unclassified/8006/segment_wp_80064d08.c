#include "actors.h"
int random_uniform(unsigned int n);
void sfx_play_panned(int slot, int arg, int value);
void sfx_play_random_sound(int base, unsigned int n, int arg, int value)
{
    int r = random_uniform(n);
    if (r == n)
        r = 0;
    sfx_play_panned(base + r, arg, value);
}
