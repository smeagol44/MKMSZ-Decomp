#ifndef MKMSZ_RESIDENT_IO_H
#define MKMSZ_RESIDENT_IO_H

#include "library_diagnostic.h"

extern int func_80096950(void);
extern int func_80092EB0(void);
extern unsigned func_8008FAC0(void *);
extern void osInvalDCache(void *, unsigned);
extern void osWritebackDCache(void *, unsigned);

/* All transferred addresses are target words. The mapped access must
 * stay volatile, including the second and subsequent status reads. */
#define IO_WORD(address) (*(volatile unsigned *)(address))
#define UNCACHED 0xA0000000
#define PI_STATUS IO_WORD(0xA4600010)

typedef struct {
    unsigned pad[3];
    unsigned base;
} PiDevicePrefix;

#endif
