#include "resource_calls.h"
#include "stage_storage.h"
#include "actors.h"
#include "file_package.h"
#include "pi_transfer.h"

/* Compressed sizes come from the first word, after a fixed-size read
 * into shared stage scratch. Raw entries need no device access. */
int file_unpacked_size(int file_id)
{
    if (file_table[file_id].flag == FILE_COMPRESSED) {
        pi_transfer_wait(file_table[file_id].start, field_80112014, 0x400, PI_CACHE_OP);
        return *(u32 *)field_80112014;
    }
    return file_table[file_id].end - file_table[file_id].start;
}
