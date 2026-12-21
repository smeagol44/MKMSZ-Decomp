extern void wess_queue_tag_stop(int, int, int);

void wess_stop_tag(int tag)
{
    wess_queue_tag_stop(tag, 0, 0);
}
