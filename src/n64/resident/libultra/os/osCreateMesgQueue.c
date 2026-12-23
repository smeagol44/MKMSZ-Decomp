#include "draw_brightness.h"
#include "pad_query.h"

extern struct Thread __osThreadTail;

/* osCreateMesgQueue */
void osCreateMesgQueue(Queue *queue, void **buffer, int capacity)
{
    queue->readers = &__osThreadTail;
    queue->writers = &__osThreadTail;
    queue->valid = 0;
    queue->first = 0;
    queue->capacity = capacity;
    queue->messages = buffer;
}
