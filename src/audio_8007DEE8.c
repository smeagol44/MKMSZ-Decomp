extern int field_800A7F84, field_800A7F88, field_800A8034;
extern int func_8007DD64(void);
extern void func_8007DFD4(void), func_80083C04(void), func_8007DE64(void);

void func_8007DEE8(int stop)
{
    if (func_8007DD64() && field_800A7F84) {
        if (field_800A7F88) func_8007DFD4();
        func_80083C04();
        field_800A7F84 = 0;
        if (stop | field_800A8034) func_8007DE64();
    }
}
