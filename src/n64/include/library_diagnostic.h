#ifndef MKMSZ_LIBRARY_DIAGNOSTIC_H
#define MKMSZ_LIBRARY_DIAGNOSTIC_H

/* The stock diagnostic returns immediately. Failing checks do not stop
 * execution and their callers still require valid pointers and sizes. */
extern void libultra_assert(char *, char *, int);

#endif
