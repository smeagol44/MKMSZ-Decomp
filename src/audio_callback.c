extern void wess_tick_service(void);

/* Incoming a0 is spilled even though the callback does not read it. */
int audio_wess_player_callback(void *context)
{
    wess_tick_service();
    return 8333;
}
