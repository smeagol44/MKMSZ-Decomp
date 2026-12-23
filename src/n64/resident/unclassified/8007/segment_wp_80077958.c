typedef struct {
    short v[8];
} ShortRow8;

extern ShortRow8 field_800AEBEC;
extern ShortRow8 field_800AEBFC;
extern short field_801114C8[8];

void button_map_store_row(short *keys, int sel)
{
    ShortRow8 a = field_800AEBEC;
    ShortRow8 b = field_800AEBFC;

    field_801114C8[a.v[sel]] = b.v[keys[sel]];
}
