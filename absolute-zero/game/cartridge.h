#ifndef AZ_CARTRIDGE_H
#define AZ_CARTRIDGE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The one supported image: MKMSZ, USA Rev. 0, 16 MiB, big-endian (.z64). The
 * player supplies it. It is only ever read. */
enum { ROM_SIZE = 0x1000000 };
bool cartridge_authentic(const uint8_t *rom, size_t size);
/* The original or the exact verified resource view. */
bool cartridge_playable(const uint8_t *rom, size_t size);
#endif
