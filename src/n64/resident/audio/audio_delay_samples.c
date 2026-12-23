int audio_delay_samples(int milliseconds, float samplesPerSecond)
{
    return (int)(milliseconds * (samplesPerSecond / 1000.0f)) & ~7;
}
