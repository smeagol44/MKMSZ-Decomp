typedef unsigned char byte;
typedef unsigned short u16;
typedef unsigned int u32;
extern int pad_find_save_note(void *pfs, u16 company, u32 game, byte *name, byte *ext, int *file_no);
extern int osPfsFileState(void *pfs, int file_no, void *state);
extern int osPfsFreeBlocks(void *pfs, u32 *bytes);
extern byte controller_pak[];
extern int D_800A0314;
extern byte D_800A0300[];
extern byte D_800A0310[];

int save_pak_is_usable_or_full(void)
{
    byte state[0x20];
    int file_no;
    u32 bytes;
    if (D_800A0314 == 0) return 0;
    if (pad_find_save_note(controller_pak, 0x3544, 0x4E4D5945, D_800A0300, D_800A0310, &file_no) == 0) return 0;
    if (osPfsFreeBlocks(controller_pak, &bytes) != 0) return 0;
    if (bytes < 0x800) return 1;
    for (file_no = 0; file_no < 16; file_no++) {
        if (osPfsFileState(controller_pak, file_no, state) != 0) return 0;
    }
    return 1;
}
