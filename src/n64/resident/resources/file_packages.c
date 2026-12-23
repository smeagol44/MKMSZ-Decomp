/* Package sizes and the stage texture package. */
#include "resource_calls.h"
#include "stage_storage.h"
#include "actors.h"
#include "file_package.h"
#include "pi_transfer.h"

extern int *stage_texture_group;
extern int *stage_texture_package;

void stage_set_texture_package(int *p)
{
    int *old = p;
    p++;
    stage_texture_group = p;
    stage_texture_package = old;
}

/* Compressed sizes come from the first word, after a fixed-size read
 * into shared stage scratch. Raw entries need no device access. */
int file_unpacked_size(int file_id)
{
    if (file_table[file_id].flag == FILE_COMPRESSED) {
        pi_transfer_wait(file_table[file_id].start, decode_buffer, 0x400, PI_CACHE_OP);
        return *(u32 *)decode_buffer;
    }
    return file_table[file_id].end - file_table[file_id].start;
}
