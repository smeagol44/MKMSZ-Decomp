extern void controller_wait(int ticks);
void fortress_player_hold(void)
{
    for (;;) {
        controller_wait(2);
    }
}
