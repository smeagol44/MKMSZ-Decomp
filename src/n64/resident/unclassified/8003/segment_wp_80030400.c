void animation_skip_phase(void);
void animation_skip_phases(unsigned short count)
{
    while (--count)
        animation_skip_phase();
}
