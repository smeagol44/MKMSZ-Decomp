extern void controller_exit_current(void);

void func_80015594(void) {
    volatile int count;

    count = count + 1;
    controller_exit_current();
}
