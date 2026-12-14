/* Call signatures reflect the words consumed and returned at these sites. */
typedef unsigned int u32;
extern u32 field_800B43C0;
extern void func_8008EC70(void), func_8008CD10(void);
extern void osSpTaskLoad(void *), osSpTaskStartGo(void *);
extern int func_8008E920(void), func_80002330(u32 *, u32);
extern void func_8008EB50(int);
extern void func_800009AC(void), func_8000060C(void);
extern u32 field_802C1BB8;

void func_80000F3C(u32 value) { field_800B43C0 = value; }

void func_800011F0(void *task)
{
    func_8008EC70();
    osSpTaskLoad(task);
    osSpTaskStartGo(task);
}

void func_80001CE8(void) { func_8008CD10(); }

int func_800023D8(u32 *p)
{
    int saved = func_8008E920();
    int result;
    func_8008EB50(1);
    result = func_80002330(p, *p);
    func_8008EB50(saved);
    return result;
}

void func_8001B53C(void) { func_800009AC(); }
void func_8001B55C(void) { func_8000060C(); }
u32 func_8002018C(void) { return field_802C1BB8; }
