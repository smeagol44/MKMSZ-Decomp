#include "actors.h"

extern int osPfsFindFile(void *pfs, u16 company, u32 game, byte *name, byte *ext, int *file_no);

int pad_find_save_note(void *pfs, u16 company, u32 game, byte *name, byte *ext, int *file_no)
{
    return osPfsFindFile(pfs, company, game, name, ext, file_no);
}
