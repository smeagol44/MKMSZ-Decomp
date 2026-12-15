extern short field_802E823A, field_800B7574, field_800B7576;

short func_80015EA4(void)
{
    unsigned short c, b, r;
    c = field_800B7576;
    b = field_800B7574;
    r = c ^ ((field_802E823A ^ (b * 32 + c * 8 - 1)) - b);
    field_800B7576 = c + 1;
    if (field_800B7576 > (short)b)
        field_800B7576 = c + 2;
    field_802E823A = b;
    field_800B7574 = r;
    return r;
}
