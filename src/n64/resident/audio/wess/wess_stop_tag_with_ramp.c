extern void wess_queue_tag_stop(int, int, int);

void wess_stop_tag_with_ramp(int tag, int releaseMs)
{
    wess_queue_tag_stop(tag, 1, releaseMs);
}
