/* Save image and its note on the Controller Pak. */
#include "actors.h"
#include "save_io.h"
#include "pad_device.h"

extern int osPfsFileState(void *, int, void *);
extern int osPfsFreeBlocks(void *, int *);
extern void *fill_bytes_signed_count(void *, int, int);
extern u32 save_checksum(u32 *);
extern int osPfsFindFile(void *pfs, u16 company, u32 game, byte *name, byte *ext, int *file_no);
typedef struct {
    u32 file_size;
    u32 game_code;
    u16 company_code;
    char ext_name[4];
    char game_name[16];
} PfsState;
extern int osPfsDeleteFile(void *pfs, u16 company_code, u32 game_code, char *game_name, char *ext_name);
extern int osPfsAllocateFile(void *, u16, u32, byte *, byte *, int, int *);

int pad_find_save_note(void *pfs, u16 company, u32 game, byte *name, byte *ext, int *file_no)
{
    return osPfsFindFile(pfs, company, game, name, ext, file_no);
}

int pad_allocate_save_note(void *pfs, u16 company, u32 game, byte *name, byte *ext, int *file_no)
{
    return osPfsAllocateFile(pfs, company, game, name, ext, 0x800, file_no);
}

int pad_delete_note(void *pfs, PfsState *state)
{
    return osPfsDeleteFile(pfs, state->company_code, state->game_code, state->game_name, state->ext_name);
}

void pad_read_note_states(void *a0, char *a1, int *out, int *flag)
{
    int i;
    for (i = 0; i < 16; i++) {
        out[i] = osPfsFileState(a0, i, a1 + i * 0x20);
    }
    if (osPfsFreeBlocks(a0, flag) != 0) {
        *flag = 0;
    }
}

int pak_read_save_image(void *pfs, int *file_no, void *data)
{
    return osPfsReadWriteFile(pfs, *file_no, 0, 0, 0x800, data);
}

int pak_write_save_image(void *pfs, int *file_no, void *data)
{
    return osPfsReadWriteFile(pfs, *file_no, 1, 0, 0x800, data);
}

u32 save_checksum(u32 *data) {
    u32 sum = 0;
    u32 saved = data[0x16];
    u32 i;
    data[0x16] = 0;
    for (i = 0; i < 0x200; i++) {
        sum ^= data[i];
    }
    data[0x16] = saved;
    return sum;
}

void save_initialize_buffer(u32 *data)
{
    int i;
    u32 one;
    fill_bytes_signed_count(data, 0, 0x800);
    data[0] = 0;
    one = 1;
    for (i = 13; i >= 0; i--) data[i + 1] = one;
    data[22] = save_checksum(data);
}
