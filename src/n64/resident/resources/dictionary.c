#include "file_package.h"
#include "stage_storage.h"
/* The 4096 dictionary slots point into the output or the literal buffer
 * immediately following the slots. No strings are copied on insertion. */
typedef unsigned char byte;
typedef unsigned int u32;
extern byte *copy_bytes_forward(byte *, const byte *, u32);

void init_package_dictionary(void)
{
    int next, width, i;
    byte *literal;
    PackagePhrase *table = (PackagePhrase *)field_80112014;
    i = 0;
    width = PACKAGE_INITIAL_BITS;
    next = 0;
    literal = (byte *)(table + PACKAGE_SLOTS);
    field_801114E8 = table;
    do {
        *literal = i;
        add_package_phrase(literal, 1, &next, &width);
        i++;
        literal++;
    } while (i < 256);
}

void add_package_phrase(byte *data, int length, int *next, int *width)
{
    field_801114E8[*next].data = data;
    field_801114E8[*next].length = length;
    (*next)++;
    if (*next == (1 << *width) - 1 && *width < PACKAGE_MAX_BITS) (*width)++;
}

int emit_package_phrase(int index, byte *output)
{
    copy_bytes_forward(output, field_801114E8[index].data, field_801114E8[index].length);
    return field_801114E8[index].length;
}
