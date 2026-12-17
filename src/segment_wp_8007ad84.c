#include "actors.h"

int func_8007AE18(void);
int func_8007AF38(Controller *self);
int func_8007B1AC(void);
int func_8007B2CC(void);
int func_8007B410(Controller *self);
int func_8007B690(Controller *self);

void func_8007AD84(int kind, Controller *self)
{
    switch (kind) {
    case 1:
        func_8007AE18();
        break;
    case 2:
        func_8007B690(self);
        break;
    case 3:
        func_8007AF38(self);
        break;
    case 4:
        func_8007B1AC();
        break;
    case 5:
        func_8007B410(self);
        break;
    case 6:
        func_8007B2CC();
        break;
    }
}
