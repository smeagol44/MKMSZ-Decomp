/* The rhythm of pad_run_pulses, computed here by hand. */
#include "pulse.h"
#include <stdio.h>
#include <string.h>

static void run(Pulse *p, char *out, int length)
{
    for (int i = 0; i < length; ++i) {
        out[i] = p->on ? '#' : '.';
        pulse_step(p);
    }
    out[length] = 0;
}

int main(void)
{
    char out[80];
    Pulse p = {0};
    run(&p, out, 4);
    if (strcmp(out, "....")) return puts("Something shakes at the start"), 1;
    /* Ends when the duration is used up, the pause included. */
    pulse_start(&p, &(Rhythm){5, 9, 3, 2, 0, 0, 1, 1});
    run(&p, out, 14);
    if (strcmp(out, "###..###......")) return printf("Steady: %s\n", out), 1;
    /* The pauses grow after every second one. */
    pulse_start(&p, &(Rhythm){5, 16, 2, 1, 0, 3, 5, 2});
    run(&p, out, 22);
    if (strcmp(out, "##.##.##....##........")) return printf("Slower: %s\n", out), 1;
    pulse_start(&p, &(Rhythm){25, 8, 8, 1, 0, 0, 1, 1});
    pulse_start(&p, &(Rhythm){5, 1, 1, 1, 0, 0, 1, 1});
    run(&p, out, 12);
    if (strcmp(out, "########....")) return printf("A weaker one interrupted: %s\n", out), 1;
    pulse_start(&p, &(Rhythm){5, 1, 1, 1, 0, 0, 1, 1});
    run(&p, out, 3);
    if (strcmp(out, "#..")) return printf("A weaker one afterwards: %s\n", out), 1;
    return puts("The rhythm holds"), 0;
}
