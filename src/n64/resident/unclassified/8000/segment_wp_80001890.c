#include "actors.h"

extern int func_8008C8C0(void *pfs, u16 company, u32 game, byte *name, byte *ext, int *file_no);

int pad_find_save_note(void *pfs, u16 company, u32 game, byte *name, byte *ext, int *file_no)
{
    return func_8008C8C0(pfs, company, game, name, ext, file_no);
}
