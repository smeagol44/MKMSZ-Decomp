void animation_skip_phase(void);
void func_80030400(unsigned short count)
{
    while (--count)
        animation_skip_phase();
}
