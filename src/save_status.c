#include "action_calls.h"
extern int func_8007AE18(void);
extern int func_8007AF38(Controller *self);
extern int func_8007B1AC(void);
extern int func_8007B2CC(void);
extern int func_8007B410(Controller *self);
extern int func_8007B690(Controller *self);

int func_8007AD84(int status, Controller *self)
{
    /* The range predicate doubles as the zero return for unknown statuses. */
    register int result __asm__("$2") = (u32)status - 1 < 6;
    if (!result)
        return result;
    switch (status) {
    case 1:
        return func_8007AE18();
    case 2:
        return func_8007B690(self);
    case 3:
        return func_8007AF38(self);
    case 4:
        return func_8007B1AC();
    case 5:
        return func_8007B410(self);
    case 6:
        return func_8007B2CC();
    }
    return 0;
}
