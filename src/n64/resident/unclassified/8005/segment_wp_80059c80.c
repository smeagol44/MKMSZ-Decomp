#include "actors.h"
extern void controller_wait(int ticks);
extern void special_ice_clone_shatter(void);
extern int special_ice_clone_test_contact(void);

void special_ice_clone_shake(short count)
{
    Actor *actor = g_current_controller->actor;
    short i;

    do {
        actor->x += 0x300;
        i = 3;
        do {
            controller_wait(1);
            if ((u16)special_ice_clone_test_contact() == 0x8000) {
                special_ice_clone_shatter();
            }
        } while (--i > 0);
        actor->x -= 0x300;
        i = 3;
        do {
            controller_wait(1);
            if ((u16)special_ice_clone_test_contact() == 0x8000) {
                special_ice_clone_shatter();
            }
        } while (--i > 0);
    } while (--count > 0);
}
