#include "actors.h"
extern int fire_802F18FC, fire_802F1920, fire_802F1904;
extern u32 script_bits;
extern void func_80031070(int), controller_wait(int), func_80028564(void);

void fire_script_0(void)
{
    fire_802F18FC = 1;
    script_bits |= 1u << g_current_controller->arg0;
    func_80031070(4);
    while (fire_802F18FC > 0) controller_wait(2);
    func_80031070(4);
    script_bits &= ~(1u << g_current_controller->arg0);
    func_80028564();
}

void fire_script_1(void)
{
    if (fire_802F1920 > 0 || fire_802F1904 > 0) func_80028564();
    fire_802F1920 = 1;
    script_bits |= 1u << g_current_controller->arg0;
    func_80031070(4);
    while (fire_802F1920 > 0 || fire_802F1904 > 0) controller_wait(2);
    func_80031070(4);
    script_bits &= ~(1u << g_current_controller->arg0);
    func_80028564();
}

void fire_script_2(void)
{
    if (fire_802F1920 > 0 || fire_802F1904 > 0) func_80028564();
    fire_802F1904 = 1;
    script_bits |= 1u << g_current_controller->arg0;
    func_80031070(4);
    while (fire_802F1904 > 0 || fire_802F1920 > 0) controller_wait(2);
    func_80031070(4);
    script_bits &= ~(1u << g_current_controller->arg0);
    func_80028564();
}
