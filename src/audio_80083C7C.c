extern int field_800A8048, field_800BA598;
extern void func_80088CE0(int);

void func_80083C7C(void)
{
    if (!--field_800A8048)
        func_80088CE0(field_800BA598);
}
