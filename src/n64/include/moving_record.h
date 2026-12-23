#ifndef MKMSZ_MOVING_RECORD_H
#define MKMSZ_MOVING_RECORD_H

#include "actors.h"

/* Table C ropes and their working copies. 800366B4 copies the run
 * +10..+37 and 80036964 initializes the working endpoint pair. */
typedef struct {
    int x, y, z, count;
    u16 w;
    short active; /* active */
    int flags;
    int parts[8];
    struct { short dx, dy, dz, w; } points[16];
} MovingRecord;
typedef char check_moving_record[sizeof(MovingRecord) == 0xB8 ? 1 : -1];

extern MovingRecord moving_record_starts[], *moving_records;
extern int moving_record_count;
extern byte *player_package;

#endif
