#ifndef BYWARD_DEFLATE_H
#define BYWARD_DEFLATE_H
/* RFC 1951, for the containers that SOUL packages use. */
#include <stddef.h>
#include <stdint.h>

/* The plain form of a deflate stream, up to `room` bytes. Returns how many,
 * or 0 if it is damaged or longer. */
size_t inflate_bytes(const uint8_t *in, size_t size, uint8_t *out, size_t room);
/* free() the result. NULL: no memory. */
uint8_t *deflate_bytes(const uint8_t *in, size_t size, size_t *out_size);
uint32_t crc32_bytes(uint32_t crc, const uint8_t *data, size_t size); /* 0 at first */
#endif
