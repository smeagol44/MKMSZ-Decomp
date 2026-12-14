/* The first destination word is cleared. The source spans the signed low-half boundary. */
extern int field_800A7FF8;
extern int field_800A7FFC;
extern int field_800A8000;
extern int field_800A8004;
extern int field_800A8008;
extern int field_800A800C;
extern int field_800A8010;
extern int field_800A8014;
extern int field_800A8018;
extern int field_800A801C;
extern int field_800A8020;
extern int field_800A8024;
extern int field_800A8028;
extern int field_800A802C;

void func_8007DC28(int *dest)
{
    dest[0] = 0;
    dest[1] = field_800A7FF8;
    dest[2] = field_800A7FFC;
    dest[3] = field_800A8000;
    dest[4] = field_800A8004;
    dest[5] = field_800A8008;
    dest[6] = field_800A800C;
    dest[7] = field_800A8010;
    dest[8] = field_800A8014;
    dest[9] = field_800A8018;
    dest[10] = field_800A801C;
    dest[11] = field_800A8020;
    dest[12] = field_800A8024;
    dest[13] = field_800A8028;
    dest[14] = field_800A802C;
}
