extern void (*field_800BCE10)(int, int);
extern int field_800BCE14;

void func_80087FD8(void (*arg0)(int, int), int arg1)
{
    field_800BCE10 = arg0;
    field_800BCE14 = arg1;
}
