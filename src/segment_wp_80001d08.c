#include "save_io.h"

extern int func_8008C260(void *, int, int, int, int, void *);

int func_80001D08(void *pfs, int *file_no, void *data)
{
    return func_8008C260(pfs, *file_no, 0, 0, 0x800, data);
}
