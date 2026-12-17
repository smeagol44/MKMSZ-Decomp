#include "actors.h"

int func_8007AE18(void);
int func_8007AF38(Controller *self);
int func_8007B1AC(void);
int func_8007B2CC(void);
int func_8007B410(Controller *self);
int func_8007B690(Controller *self);

int func_8007AD84(int kind, Controller *self)
{
    switch (kind) {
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
    /* Out of range: v0 still holds the zero from the range check. */
}
