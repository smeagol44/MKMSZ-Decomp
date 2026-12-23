#include "actors.h"
typedef struct {
    u32 file_size;
    u32 game_code;
    u16 company_code;
    char ext_name[4];
    char game_name[16];
} PfsState;
extern int osPfsDeleteFile(void *pfs, u16 company_code, u32 game_code, char *game_name, char *ext_name);

int pad_delete_note(void *pfs, PfsState *state)
{
    return osPfsDeleteFile(pfs, state->company_code, state->game_code, state->game_name, state->ext_name);
}
