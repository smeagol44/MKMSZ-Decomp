#ifndef MKMSZ_TEXT_FORMAT_H
#define MKMSZ_TEXT_FORMAT_H

#include "variadic.h"

/* Takes a run of characters and returns the next output position, or
 * zero to stop. */
typedef char *(*TextSink)(char *out, const char *text, unsigned length);

extern int _Printf(TextSink sink, char *out, const char *format, VariadicCursor values);
extern int libc_sprintf(char *out, const char *format, ...);
extern char *proutSprintf(char *out, const char *text, unsigned length);
extern char *libc_strchr(const char *text, int wanted);
extern char *libc_memcpy(char *to, const char *from, unsigned length);
extern int libc_strlen(const char *text);

#endif
