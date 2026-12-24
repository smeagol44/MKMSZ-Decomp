#include <byward/coroutine.h>
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%d: %s\n", __LINE__, #x); return 1; } } while (0)

typedef struct {
    Coroutine *self;
    int count, limit;
    bool stop, ended;
} Job;

static void work(void *opaque)
{
    Job *j = opaque;
    int sum = 0;
    while (!j->stop && j->count < j->limit) {
        sum += ++j->count;
        coroutine_yield(j->self);
    }
    j->count = sum; /* locals live through every switch */
    j->ended = true;
}

int main(void)
{
    Job a = {.limit = 3}, b = {.limit = 100}, never = {.limit = 1, .stop = true};
    CHECK((a.self = coroutine_open(64 << 10, work, &a)) && (b.self = coroutine_open(64 << 10, work, &b)));
    CHECK(!a.count);
    for (int i = 1; i <= 3; i++)
        CHECK(coroutine_resume(a.self) && a.count == i && coroutine_resume(b.self) && b.count == i);
    CHECK(!coroutine_resume(a.self) && a.count == 6 && a.ended);
    CHECK(!coroutine_resume(a.self) && a.count == 6); /* stays finished */
    b.stop = true;
    coroutine_close(b.self);
    CHECK(b.ended && b.count == 6);
    coroutine_close(a.self);
    CHECK((never.self = coroutine_open(64 << 10, work, &never)));
    coroutine_close(never.self); /* closing one that never ran runs it */
    CHECK(never.ended && !never.count);
    coroutine_close(NULL);
    puts("Interleaved, finished and stopped coroutines passed");
    return 0;
}
