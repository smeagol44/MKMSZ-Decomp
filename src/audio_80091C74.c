float synth_advance_level(float level, int samples, int whole, int fraction)
{
    float factor, scale;
    int bit;

    /* Apply the 16.16 factor once per complete group of eight samples. */
    samples >>= 3;
    if (!samples)
        return level;
    factor = ((int)((unsigned)whole << 16) + (float)(fraction & 0xFFFF)) / 65536.0f;
    scale = 1.0f;
    for (bit = 0; bit < 32; bit++) {
        if (samples & 1)
            scale *= factor;
        samples >>= 1;
        if (!samples)
            break;
        factor *= factor;
    }
    return level * scale;
}
