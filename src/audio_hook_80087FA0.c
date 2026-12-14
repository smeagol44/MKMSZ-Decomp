extern void (*field_800BCE10)(int, int);
extern int field_800BCE14;

void func_80087FA0(int value)
{
    if (field_800BCE10) field_800BCE10(field_800BCE14, value);
}
