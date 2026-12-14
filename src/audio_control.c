extern int field_800A7F84, field_800A8034;
extern void func_80083DBC(void), func_80083DD4(void);
extern void func_80083C20(void), func_80083BFC(void);

void func_8007DE44(void) { func_80083DBC(); }
void func_8007DE64(void) { func_80083DD4(); }

int func_8007DE84(void)
{
    int changed = 0;
    if (!field_800A7F84) {
        func_80083C20();
        if (!field_800A8034) func_8007DE44();
        func_80083BFC();
        field_800A7F84 = 1;
        changed = 1;
    }
    return changed;
}
