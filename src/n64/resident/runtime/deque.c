/* Intrusive links occupy the first two words of each node. The pop
 * wrappers deliberately nest the same mask save/restore as removal. */
#include "pi_transfer.h"
extern int osGetIntMask(void);
extern int osSetIntMask(int);

Link *deque_push_front(Deque *list, Link *node)
{
    if (node) {
        int mask = osGetIntMask();
        osSetIntMask(1);
        node->prev = 0;
        node->next = list->first;
        if (node->next) list->first->prev = node;
        else list->last = node;
        list->first = node;
        osSetIntMask(mask);
    }
    return node;
}

Link *deque_push_back(Deque *list, Link *node)
{
    if (node) {
        int mask = osGetIntMask();
        osSetIntMask(1);
        node->next = 0;
        node->prev = list->last;
        if (node->prev) list->last->next = node;
        else list->first = node;
        list->last = node;
        osSetIntMask(mask);
    }
    return node;
}

/* A nonempty list requires a valid member. There is no membership scan. */
Link *deque_remove(Deque *list, Link *node)
{
    int mask = osGetIntMask();
    osSetIntMask(1);
    if (list->first) {
        if (node->prev) node->prev->next = node->next;
        else list->first = node->next;
        if (node->next) node->next->prev = node->prev;
        else list->last = node->prev;
        node->next = 0;
        node->prev = 0;
    } else {
        node = 0;
    }
    osSetIntMask(mask);
    return node;
}

Link *deque_pop_front(Deque *list)
{
    int mask = osGetIntMask();
    Link *result;
    osSetIntMask(1);
    result = deque_remove(list, list->first);
    osSetIntMask(mask);
    return result;
}

Link *deque_pop_back(Deque *list)
{
    int mask = osGetIntMask();
    Link *result;
    osSetIntMask(1);
    result = deque_remove(list, list->last);
    osSetIntMask(mask);
    return result;
}

void deque_init(Deque *list, void *node, int stride, unsigned count)
{
    Link *cursor;
    unsigned left;
    int mask = osGetIntMask();
    osSetIntMask(1);
    if (!count) {
        list->first = 0;
        list->last = 0;
    } else {
        cursor = (Link *)node;
        list->first = cursor;
        cursor->prev = 0;
        left = count - 1;
        while (left) {
            Link *prev = cursor;
            cursor = (Link *)((unsigned char *)cursor + stride);
            cursor->prev = prev;
            left--;
            prev->next = cursor;
        }
        cursor->next = 0;
        list->last = cursor;
    }
    osSetIntMask(mask);
}
