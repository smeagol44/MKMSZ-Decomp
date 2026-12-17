/* Call signatures reflect the words consumed and returned at these sites. */
typedef unsigned int u32;
extern u32 field_800B43C0;
extern void func_8008EC70(void);
extern int func_8008CD10(void *);
extern void osSpTaskLoad(void *), osSpTaskStartGo(void *);
extern void func_800009AC(void), func_8000060C(void);
extern u32 field_802C1BB8;

void func_80000F3C(u32 value) { field_800B43C0 = value; }

void func_800011F0(void *task)
{
    func_8008EC70();
    osSpTaskLoad(task);
    osSpTaskStartGo(task);
}

int func_80001CE8(void *arg) { return func_8008CD10(arg); }

void func_8001B53C(void) { func_800009AC(); }
void func_8001B55C(void) { func_8000060C(); }
u32 func_8002018C(void) { return field_802C1BB8; }
