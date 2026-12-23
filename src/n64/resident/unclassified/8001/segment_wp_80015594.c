extern void controller_exit_current(void);

void input_release_button_11(void) {
    volatile int count;

    count = count + 1;
    controller_exit_current();
}
