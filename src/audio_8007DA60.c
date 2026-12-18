/* Apply each selected setting. The flag word is re-read after each write. */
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

void func_8007DA60(int *config)
{
    if (config[0] & 0x0001) field_800A7FF8 = config[1];
    if (config[0] & 0x0002) field_800A7FFC = config[2];
    if (config[0] & 0x0004) field_800A8000 = config[3];
    if (config[0] & 0x0008) field_800A8004 = config[4];
    if (config[0] & 0x0010) field_800A8008 = config[5];
    if (config[0] & 0x0020) field_800A800C = config[6];
    if (config[0] & 0x0040) field_800A8010 = config[7];
    if (config[0] & 0x0080) field_800A8014 = config[8];
    if (config[0] & 0x0100) field_800A8018 = config[9];
    if (config[0] & 0x0200) field_800A801C = config[10];
    if (config[0] & 0x0400) field_800A8020 = config[11];
    if (config[0] & 0x0800) field_800A8024 = config[12];
    if (config[0] & 0x1000) field_800A8028 = config[13];
    if (config[0] & 0x2000) field_800A802C = config[14];
}
