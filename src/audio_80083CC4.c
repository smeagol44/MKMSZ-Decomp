/* Signed 16-bit inputs are extended before the two low-64-bit products.
 * Both divisions call the unsigned helper. */
int wess_compute_track_step(short ticksPerSecond, short pulsesPerBeat, short beatsPerMinute)
{
    return (unsigned long long)beatsPerMinute * 65536 * pulsesPerBeat / 60 / ticksPerSecond;
}
