typedef void (*AudioHook)(void);
extern AudioHook field_800BA590;

void func_80083B70(AudioHook callback)
{
    field_800BA590 = callback;
}

void func_80083B7C(void)
{
    if (field_800BA590) field_800BA590();
}
