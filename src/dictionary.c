#include "stage_storage.h"
/* The 4096 dictionary slots point into the output or the literal buffer
 * immediately following the slots. No strings are copied on insertion. */
typedef unsigned char byte;
typedef unsigned int u32;
typedef struct {
    int length;
    byte *data;
} Phrase;

extern Phrase *field_801114E8;
extern byte *func_8008E854(byte *, const byte *, u32);
void func_8007C938(byte *, int, int *, int *);

void func_8007C8C0(void)
{
    int next, width, i;
    byte *literal;
    Phrase *table = (Phrase *)field_80112014;
    i = 0;
    width = 9;
    next = 0;
    literal = (byte *)(table + 4096);
    field_801114E8 = table;
    do {
        *literal = i;
        func_8007C938(literal, 1, &next, &width);
        i++;
        literal++;
    } while (i < 256);
}

void func_8007C938(byte *data, int length, int *next, int *width)
{
    field_801114E8[*next].data = data;
    field_801114E8[*next].length = length;
    (*next)++;
    if (*next == (1 << *width) - 1 && *width < 12) (*width)++;
}

int func_8007C998(int index, byte *output)
{
    func_8008E854(output, field_801114E8[index].data, field_801114E8[index].length);
    return field_801114E8[index].length;
}
