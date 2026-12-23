#ifndef EVENT_REGION_H
#define EVENT_REGION_H

/* Indexed through 80111FF8. Only the accessed words and halfwords are
 * modeled. Both Bridge callbacks and the dispatcher use a 0x48 stride. */
typedef struct {
    unsigned char pad0[0x2C];
    int x;
    int y;
    unsigned char pad34[4];
    short flags, frame_count;
    unsigned char pad3C[0xC];
} EventRegion;

extern EventRegion *scene_objects;

#endif
