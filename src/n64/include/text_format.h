#ifndef MKMSZ_TEXT_FORMAT_H
#define MKMSZ_TEXT_FORMAT_H

#include "variadic.h"

/* Takes a run of characters and returns the next output position, or
 * zero to stop. */
typedef char *(*TextSink)(char *out, const char *text, unsigned length);

extern int text_format(TextSink sink, char *out, const char *format, VariadicCursor values);
extern int string_format(char *out, const char *format, ...);
extern char *string_sink(char *out, const char *text, unsigned length);
extern char *string_find_char(const char *text, int wanted);
extern char *copy_bytes_forward(char *to, const char *from, unsigned length);
extern int string_byte_length(const char *text);

#endif
