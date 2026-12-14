extern void (*field_800A7FA0)(int, int);
extern int field_800A7FA4;

void func_8007DCE0(int value)
{
    if (field_800A7FA0) field_800A7FA0(field_800A7FA4, value);
}
