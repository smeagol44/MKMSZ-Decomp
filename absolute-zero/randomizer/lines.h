#ifndef AZ_LINES_H
#define AZ_LINES_H
/* Text files of key=value lines, which the runs and the choices are kept in.
 * Lines with other keys are passed over, so older versions can read them. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    char *text;
    size_t size, length; /* length also counts what didn't fit */
} Lines;
void lines_add(Lines *o, const char *format, ...);
void lines_hex(Lines *o, const char *key, const uint8_t *bytes, size_t count);
/* The value of a key: its start in the text, up to the end of the line. NULL
 * without such a line. */
const char *lines_seek(const char *text, const char *key);
/* Copied and cut to `size`. False without such a line. */
bool lines_text(const char *text, const char *key, char *to, size_t size);
/* A list of numbers within a range. A missing key leaves them alone. */
bool lines_numbers(const char *text, const char *key, long low, long high, long *to, unsigned count);
bool lines_unhex(const char *text, const char *key, uint8_t *bytes, size_t count);
#endif
