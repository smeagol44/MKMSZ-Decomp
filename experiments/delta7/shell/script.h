/* The shared input script and frame schedules for every adapter. */
#ifndef AURORA_SCRIPT_H
#define AURORA_SCRIPT_H
#include "shell_core.h"

/* Times in ns. Several sit within 1 ms of a tick boundary
 * (k x 33,333,333.3 ns). Truncated to whole milliseconds, an input just after
 * a boundary that is not itself a whole millisecond moves to the earlier tick. */
static const ShellInput SCRIPT[] = {
    {100000000, 0, 1}, {180000000, 0, 0}, {233000001, 0, 1}, {266666000, 0, 0},
    {399999500, 1, 1}, {400100000, 1, 0}, {533332900, 0, 1}, {600000000, 0, 0},
    {766666500, 0, 1}, {766700000, 0, 0}, {999999999, 1, 1}, {1000000001, 1, 0},
    {1299999700, 0, 1}, {1366666000, 0, 0}, {1733333000, 0, 1}, {1900000000, 0, 0},
};
#define SCRIPT_N ((int)(sizeof SCRIPT / sizeof SCRIPT[0]))
static const int RATES[] = {30, 60, 144, 240};
#define RATES_N 4
#define RUN_NS 3000000000LL
#endif
