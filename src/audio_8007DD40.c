extern void (*field_800A7FA0)(int, int);
extern int field_800A7FA4;

void func_8007DD40(void (*arg0)(int, int), int arg1)
{
    field_800A7FA0 = arg0;
    field_800A7FA4 = arg1;
}
