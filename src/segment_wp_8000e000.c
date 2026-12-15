#include "actors.h"
extern void func_8007F548(void);
extern void func_80023A98(short);
extern void func_80024234(void);
extern void palette_upload(byte *source, short count, short id, short mode);
extern byte field_8009A8AC[];

void func_8000E000(short mode)
{
    func_8007F548();
    if (mode == 2) func_80024234();
    else func_80023A98(mode);
    palette_upload(field_8009A8AC, 0x100, 0x1C1, 0);
}
