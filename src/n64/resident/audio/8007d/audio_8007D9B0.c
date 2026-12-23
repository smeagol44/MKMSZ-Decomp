extern unsigned char field_800BA3F4[];
extern void wess_shutdown_system(int), alClose(int *);

void audio_shutdown(void)
{
    wess_shutdown_system(1);
    alClose((int *)field_800BA3F4);
}
