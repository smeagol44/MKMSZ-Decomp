extern void wess_queue_event_stop(int, int, int);

void wess_stop_sequence_with_ramp(int id, int releaseMs)
{
    wess_queue_event_stop(id, 1, releaseMs);
}
