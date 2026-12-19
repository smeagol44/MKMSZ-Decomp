#include "sequence.h"

/* Setup stores the target word without calling it or setting active. */
typedef struct {
    unsigned char active, key;
    short value;
    unsigned target;
} AudioMarker;

extern int field_800A8024;
