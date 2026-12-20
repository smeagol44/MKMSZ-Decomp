/* Native host differential test. Model the mask calls, not N64 scheduling. */
#include <assert.h>
#include <string.h>
#include "deque.c"

static int mask = 0x1234;
static unsigned writes;

int func_8008E920(void) { return mask; }
int func_8008EB50(int new_mask)
{
    int previous = mask;
    mask = new_mask;
    ++writes;
    return previous;
}

typedef struct { Link link; unsigned guard; } Item;

int main(void)
{
    Item nodes[8];
    Deque q;
    Link *model[8];
    unsigned i, n, step;
    unsigned state = 42;

    assert(func_8008EB50(1) == 0x1234 && mask == 1);
    assert(func_8008EB50(0x1234) == 1 && mask == 0x1234);
    assert(writes == 2);
    writes = 0;
    for (i = 0; i < 8; ++i) nodes[i].guard = i + 1;
    for (unsigned initial = 0; initial <= 8; ++initial) {
        deque_init(&q, &nodes[0].link, sizeof(Item), initial);
        n = initial;
        for (i = 0; i < n; ++i) model[i] = &nodes[i].link;
        for (step = 0; step < 1024; ++step) {
            assert(mask == 0x1234);
            assert(q.first == (n ? model[0] : 0));
            assert(q.last == (n ? model[n-1] : 0));
            for (i = 0; i < n; ++i) {
                assert(model[i]->prev == (i ? model[i-1] : 0));
                assert(model[i]->next == (i + 1 < n ? model[i+1] : 0));
            }
            state = state * 1664525u + 1013904223u;
            unsigned op = (state >> 16) % 5;
            writes = 0;
            if (op < 2 && n < 8) {
                Item *free_node = nodes;
                for (i = 0; i < n;) {
                    if (model[i++] == &free_node->link) { ++free_node; i = 0; }
                }
                Link *p = &free_node->link;
                if (op) {
                    assert(deque_push_back(&q, p) == p);
                    model[n] = p;
                } else {
                    assert(deque_push_front(&q, p) == p);
                    memmove(model + 1, model, n * sizeof(*model));
                    model[0] = p;
                }
                ++n;
                assert(writes == 2);
            } else {
                i = !n || op == 2 ? 0 : op == 3 ? n - 1 : state % n;
                Link *want = n ? model[i] : 0;
                Link *got = op == 2 ? deque_pop_front(&q) :
                            op == 3 ? deque_pop_back(&q) : deque_remove(&q, want);
                assert(got == want);
                assert(writes == (op == 2 || op == 3 ? 4 : 2));
                if (n) {
                    assert(!got->prev && !got->next);
                    --n;
                    memmove(model + i, model + i + 1, (n - i) * sizeof(*model));
                }
            }
        }
        assert(!deque_push_front(&q, 0) && !deque_push_back(&q, 0));
        assert(mask == 0x1234);
        for (i = 0; i < 8; ++i) assert(nodes[i].guard == i + 1);
    }
    return 0;
}
