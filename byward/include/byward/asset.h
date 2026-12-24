#ifndef BYWARD_ASSET_H
#define BYWARD_ASSET_H
#include <stddef.h>

/* A file that the program carries inside itself, so that nothing has to be
 * found at run time. byward_embed() in byward/cmake/Byward.cmake turns files
 * into constants of this type. */
typedef struct {
    const unsigned char *bytes;
    size_t size;
} Asset;
#endif
