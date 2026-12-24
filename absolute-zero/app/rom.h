#ifndef ABSOLUTE_ZERO_ROM_H
#define ABSOLUTE_ZERO_ROM_H
#include <stdbool.h>

/* NULL if the file is the supported image, otherwise what to tell the
 * player. Reads and hashes the whole file and never writes to it. */
const char *rom_problem(const char *path);
/* An image next to the program (or the AppImage) that passes the check,
 * to be released with SDL_free, or NULL. */
char *rom_nearby(void);
#endif
