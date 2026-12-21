extern volatile int D_802E7DAC;
extern volatile int D_802E7298;
int display_wait_for_swap_idle(int unused) {
    while (D_802E7DAC >= 0 || D_802E7298 >= 0) ;
    return 0;
}
