extern int field_800A7F90;
extern unsigned char *field_800A7F94;
extern void func_80083C18(int);

void func_8007DF84(void)
{
    int value;
    if (field_800A7F90) {
        value = (int)field_800A7F94;
        if (value) {
            func_80083C18(value);
            field_800A7F94 = 0;
        }
        field_800A7F90 = 0;
    }
}
