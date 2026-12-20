extern void wess_queue_global_stop(int, int);

void wess_stop_all(void)
{
    wess_queue_global_stop(0, 0);
}
