/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
#include "action_calls.h"
extern void func_80005FB8(int, int *);
extern void func_80009B84(void);
extern void func_80007A4C(int);
extern void func_80032810(void);
extern void func_8000609C(int, int *);
extern void func_800080A4(void);
extern void func_80004FE0(void);
extern void func_800062C0(void);
extern void func_8002B2E4(void);

void func_8000604C(void)
{
    func_80005FB8(0x50, &func_80009B84);
}

void func_80008394(void)
{
    if (g_current_controller->field6BC & 0x80)
{
        func_80007A4C(5);
    } else {
        func_80005FB8(0x30, &func_80009B84);
        func_80032810();
        func_8000609C(0x50, &func_80009B84);
    }
    func_8000B830();
}

void func_800095BC(void)
{
    func_800080A4();
    func_80005FB8(0x30, &func_80009B84);
    func_80004FE0();
}

void func_80009B44(void)
{
    func_8002B2E4();
    func_80009BB4();
    func_8000609C(0x50, &func_80009B84);
    func_800062C0();
}
