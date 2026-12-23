extern unsigned int wess_ticks, wess_fraction;
/* volatile: IDO then keeps the fraction sum in v0 as in the ROM; the
 * qualifier is inferred from codegen, not from a recovered declaration. */
extern volatile unsigned int wess_elapsed;
extern int wess_active;
extern void wess_drain_queue(void), wess_advance_tracks(void);

int wess_tick_service(void)
{
    wess_ticks++;
    wess_fraction += 0x85555;
    wess_elapsed += wess_fraction >> 16;
    wess_fraction &= 0xFFFF;
    if (wess_active) {
        wess_drain_queue();
        wess_advance_tracks();
    }
    return 0;
}
