/* Headless adapter: feeds the script at its exact times. */
#include <stdio.h>
#include "script.h"

int main(void)
{
    for (int r = 0; r < RATES_N; r++) {
        ShellCore c; shell_init(&c);
        int next = 0; uint32_t present = 2166136261u;
        for (int64_t j = 0; j * 1000000000LL / RATES[r] <= RUN_NS; j++) {
            int64_t now = j * 1000000000LL / RATES[r];
            while (next < SCRIPT_N && SCRIPT[next].t_ns <= now) shell_push(&c, SCRIPT[next++]);
            shell_advance(&c, now);
            ShellDrawn d = shell_present(&c, now, 1);
            present = (present ^ (uint32_t)(d.x_e9 / 1000000)) * 16777619u;
        }
        printf("headless %d ticks %lld digest %08x present %08x\n", RATES[r], (long long)c.ticks, c.digest, present);
    }
    return 0;
}
