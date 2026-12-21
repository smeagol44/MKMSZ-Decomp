extern unsigned char field_800BA3F4[];
extern void wess_shutdown_system(int), synth_detach(int *);

void audio_shutdown(void)
{
    wess_shutdown_system(1);
    synth_detach((int *)field_800BA3F4);
}
