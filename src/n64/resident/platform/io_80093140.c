#include "resident_io.h"

extern char field_800B4130[], field_800B4134[];

int si_read_word(unsigned address, unsigned *out)
{
    if (address & 3)
        library_diagnostic_stub(field_800B4130, field_800B4134, 51);
    if (!out)
        library_diagnostic_stub(field_800B4130, field_800B4134, 52);
    if (func_80096950())
        return -1;
    *out = IO_WORD(address | UNCACHED);
    return 0;
}
