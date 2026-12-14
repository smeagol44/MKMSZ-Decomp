extern int wess_active, field_800A8034;

void func_80083DBC(void)
{
    wess_active = 0;
    field_800A8034 = 1;
}

void func_80083DD4(void)
{
    field_800A8034 = 0;
}
