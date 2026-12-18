typedef void (*AudioHook)(unsigned char *, int, int);
extern AudioHook field_800BA590;

void func_80083B70(AudioHook callback)
{
    field_800BA590 = callback;
}

/* All three callers supply a diagnostic string and two zeros. */
void func_80083B7C(unsigned char *message, int arg1, int arg2)
{
    if (field_800BA590) field_800BA590(message, arg1, arg2);
}
