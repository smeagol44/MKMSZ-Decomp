typedef struct {
    short v[8];
} ShortRow8;

extern ShortRow8 field_800AEBEC;
extern ShortRow8 field_800AEBFC;
extern short field_801114C8[8];

void button_map_to_rows(short *out)
{
    ShortRow8 a = field_800AEBEC;
    ShortRow8 b = field_800AEBFC;
    int i;
    int j;

    for (i = 0; i < 8; i++) {
        out[i] = 8;
        for (j = 0; j < 8; j++) {
            if ((unsigned short)field_801114C8[a.v[i]] & b.v[j]) {
                out[i] = j;
                break;
            }
        }
    }
}
