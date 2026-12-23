#include "save_io.h"

extern int osPfsAllocateFile(void *, u16, u32, byte *, byte *, int, int *);

int pad_allocate_save_note(void *pfs, u16 company, u32 game, byte *name, byte *ext, int *file_no)
{
    return osPfsAllocateFile(pfs, company, game, name, ext, 0x800, file_no);
}
