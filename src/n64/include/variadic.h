#ifndef MKMSZ_VARIADIC_H
#define MKMSZ_VARIADIC_H

/* O32 argument cursor for the period compiler. Every argument takes
 * whole words and 8-byte values start on an 8-byte boundary. */
typedef char *VariadicCursor;

#ifdef __clang__
/* Clang has no such builtin. This keeps the unit compiling for the layout and
 * link checks. It is no host interface: call the host's own formatter there. */
#define VARIADIC_START(cursor, last) ((cursor) = (char *)(&(last) + 1))
#else
#define VARIADIC_START(cursor, last) ((cursor) = (char *)__builtin_next_arg(last))
#endif
#define VARIADIC_WORD(cursor, type) \
    ((cursor) = (char *)(((int)(cursor) + 3 & -4) + 4), *(type *)((cursor) - 4))
#define VARIADIC_PAIR(cursor, type) \
    ((cursor) = (char *)(((int)(cursor) + 7 & -8) + 8), *(type *)((cursor) - 8))

#endif
