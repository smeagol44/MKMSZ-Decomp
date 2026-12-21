extern void wess_queue_event_stop(int, int, int);

void wess_stop_sequence(int id)
{
    wess_queue_event_stop(id, 0, 0);
}
