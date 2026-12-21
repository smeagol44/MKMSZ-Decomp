#ifndef MKMSZ_SCENE_BLOCK_H
#define MKMSZ_SCENE_BLOCK_H
#include "actors.h"

/* First counted array of the scene file, before floors, moving records
 * and triggers. Fire indexes this same collision list for wall contacts. */
typedef struct {
    int x, y, z, width, height, field14;
    u32 flags;
    byte pad1C[0x20];
} Block;
typedef char check_block_stride[sizeof(Block) == 0x3C ? 1 : -1];
extern Block *field_802E729C;

#endif
