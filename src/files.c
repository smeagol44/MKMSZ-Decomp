#include "file_package.h"
#include "pi_transfer.h"

typedef unsigned int u32;

/* A return of one is unconditional, including after decoding. */
int raw_file_load(int id, void *dst)
{
    if (file_table[id].flag == FILE_COMPRESSED) {
        load_compressed_package(file_table[id].start,
                      file_table[id].end - file_table[id].start, dst);
    } else {
        pi_transfer_wait(file_table[id].start, dst,
                      file_table[id].end - file_table[id].start, PI_CACHE_OP);
    }
    return 1;
}

void load_compressed_package(u32 start, u32 size, void *dst)
{
    init_package_dictionary();
    decode_package_codes(start, size, dst);
}

void file_read_chunk(u32 *cursor, u32 *left, void *dst)
{
    u32 size = *left;
    if (size > PACKAGE_CHUNK_BYTES) size = PACKAGE_CHUNK_BYTES;
    pi_transfer_wait(*cursor, dst, size, PI_CACHE_OP);
    *cursor += size;
    *left -= size;
}
