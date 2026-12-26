#ifndef AZ_ENVIRONMENT_H
#define AZ_ENVIRONMENT_H
#include <stdbool.h>
#include <stdint.h>

/* Resident coordinates, positive y down. A mechanism samples both bodies
 * before publishing any reactions. It owns neither controllers nor lives. */
enum { MECHANISMS = 3, COLUMN_UP = -324, HAMMER_HIT = 16, HAMMER_LAST = 50,
       FALL_COMMITTED = 304, FALL_LIMIT = 1100 };
typedef struct {
    bool live, held;
    int x, y, left, right, top, bottom;
} Body;
typedef struct {
    unsigned phase, wait, hit, killed;
    int y, speed;
} Mechanism;
typedef struct {
    bool active;
    Mechanism device[MECHANISMS];
    unsigned plunging, crushed[2], falling[2], landed[2], tremor[MECHANISMS], shake;
} Environment;
typedef struct {
    unsigned crush, graze, repeat, strike, retract, scream, lost, landing;
    int source[2];
} Contacts;

void column_tick(Mechanism *m, const Body body[2], int x, unsigned delay, unsigned bit, Contacts *out);
void hammer_tick(Mechanism *m, const Body body[2], int x, unsigned delay, unsigned bit, Contacts *out);
void abyss_tick(Environment *e, const Body body[2], Contacts *out);
#endif
