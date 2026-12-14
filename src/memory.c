typedef unsigned char byte;
typedef unsigned int u32;

typedef struct {
    u32 start, cursor, length, fieldC;
} Arena;

typedef struct PairLink {
    struct PairLink *next, *prev;
} PairLink;

void func_80088D7C(PairLink *node)
{
    if (node->next) node->next->prev = node->prev;
    if (node->prev) node->prev->next = node->next;
}

void func_80088DB0(Arena *arena, u32 address, u32 length)
{
    int pad = 16 - (address & 15);
    if (pad != 16) arena->start = address + pad;
    else arena->start = address;
    arena->length = length;
    arena->fieldC = 0;
    arena->cursor = arena->start;
}

typedef struct Link {
    struct Link *next;
} Link;
typedef struct {
    byte pad[0x2C];
    Link *head;
} ListView;
extern ListView *field_800A8210;

Link *func_800892BC(void)
{
    ListView *list = field_800A8210;
    Link *head = list->head, *result = 0;
    if (head) {
        result = head;
        list->head = result->next;
        result->next = 0;
    }
    return result;
}

void func_800892E8(Link *entry)
{
    ListView *list = field_800A8210;
    entry->next = list->head;
    list->head = entry;
}

int func_8008E830(const char *s)
{
    const char *p = s;
    while (*p) p++;
    return p - s;
}

byte *func_8008E854(byte *dst, const byte *src, u32 count)
{
    byte *out = dst;
    while (count) {
        *out++ = *src++;
        count--;
    }
    return dst;
}

typedef struct {
    u32 field0, field4, field8;
    short fieldC, fieldE;
    u32 field10;
} RecordView;

void func_80091D00(RecordView *record, u32 a, u32 b, u32 c)
{
    record->field0 = 0;
    record->field4 = a;
    record->field8 = b;
    record->fieldC = 0;
    record->fieldE = 0;
    record->field10 = c;
}

int func_800924F0(u32 *dst, int mode, u32 value)
{
    if (mode == 1) *dst = value;
    return 0;
}
