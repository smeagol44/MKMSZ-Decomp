extern volatile int D_802E7DAC;
extern volatile int D_802E7298;
int func_80000A48(void) {
    while (D_802E7DAC >= 0 || D_802E7298 >= 0) ;
    return 0;
}
