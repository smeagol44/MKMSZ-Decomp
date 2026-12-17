#include "action_calls.h"
#include "restart.h"
extern u16 *field_800A370C[];
extern u16 field_8009A864[];
extern u16 func_8000789C(u16 *);
extern void func_80007914(u16 *);
extern void func_80006854(void), func_80004DF4(void), func_8000BE30(void);
extern int func_800349C0(void), func_80008818(void);

void func_80004390(void)
{
    int status, level;
    u16 *choice;
    if (g_player_controller->field6BC & 0x1000) func_80005D74();
    if (g_current_controller->actor->field78 == 11) {
        status = (u16)func_800349C0();
        if (status == 0x8000) {
            level = difficulty + g_current_controller->field6D0;
            if (level >= 8 || (level >= 4 && (u16)func_8000789C(field_8009A864) == status))
                func_8000BE30();
            else
                func_80004DF4();
        }
    }
    choice = field_800A370C[g_current_controller->actor->field78];
    if ((u16)func_80004744() == 0x4000 || (g_current_controller->field6BC & 0x10)) {
        func_80007914(choice);
        return;
    }
    if ((u16)func_80008818() == 0x8000) {
        RESUME_WITH_TARGET(func_800069B0);
    } else {
        RESUME_WITH_TARGET(func_80006854);
    }
}
