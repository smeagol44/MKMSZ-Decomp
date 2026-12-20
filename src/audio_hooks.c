typedef void (*AudioHook)(unsigned char *, int, int);
extern AudioHook field_800BA590;

void audio_set_diagnostic(AudioHook callback)
{
    field_800BA590 = callback;
}

/* All three callers supply a diagnostic string and two zeros. */
void audio_report_diagnostic(unsigned char *message, int arg1, int arg2)
{
    if (field_800BA590) field_800BA590(message, arg1, arg2);
}
