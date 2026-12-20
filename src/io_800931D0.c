#include "resident_io.h"

extern char field_800B4140[], field_800B4144[];

int si_write_word(unsigned address, unsigned value)
{
    if (address & 3)
        library_diagnostic_stub(field_800B4140, field_800B4144, 52);
    if (func_80096950())
        return -1;
    IO_WORD(address | UNCACHED) = value;
    return 0;
}
