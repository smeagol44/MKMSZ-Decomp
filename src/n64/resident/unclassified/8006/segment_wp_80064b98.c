extern int random_uniform(unsigned int n);
extern void sfx_play_kind_sound(int, int, int, int);

void sfx_play_random_kind_sound(int base, unsigned int n, int b, int c, int d)
{
    int r = random_uniform(n);
    if (r == n) {
        r = 0;
    }
    sfx_play_kind_sound(base + r, b, c, d);
}
