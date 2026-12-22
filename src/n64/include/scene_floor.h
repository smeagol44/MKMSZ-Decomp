#ifndef MKMSZ_SCENE_FLOOR_H
#define MKMSZ_SCENE_FLOOR_H

/* Second counted array of the scene file, 0xB8 bytes per floor. The
 * horizontal ends are signed offsets from x. Every process that moves a
 * floor leaves its last vertical step at +B4 and sets flags at +94. */
typedef struct {
    int x, y, z;
    unsigned char padC[4];
    short left;
    unsigned char pad12[6];
    short right;
    unsigned char pad1A[0x7A];
    unsigned int flags;
    unsigned char pad98[0x1C];
    int step;
} SceneFloor;
typedef char check_scene_floor[sizeof(SceneFloor) == 0xB8 ? 1 : -1];

#endif
