#include "save_io.h"

extern int func_8008B7D0(void *, u16, u32, byte *, byte *, int, int *);

int pad_allocate_save_note(void *pfs, u16 company, u32 game, byte *name, byte *ext, int *file_no)
{
    return func_8008B7D0(pfs, company, game, name, ext, 0x800, file_no);
}
