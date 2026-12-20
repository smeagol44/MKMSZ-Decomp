extern void controller_wait(int ticks);
extern void func_80080A88(int id, int arg, int extra);
extern void controller_exit_current(void);
typedef unsigned char byte;
void bridge_start_delayed_track(void) {
    byte buf[0x18];
    controller_wait(0x78);
    *(int *)buf = 0x100;
    buf[11] = 1;
    func_80080A88(0x23A, 1, (int)buf);
    controller_exit_current();
}
