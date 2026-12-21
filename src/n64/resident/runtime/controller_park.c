extern void controller_wait(int ticks);
void controller_park(void)
{
    for (;;) controller_wait(0x1000);
}
