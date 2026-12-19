/* Original synthetic fixture. A telescoping beacon trips a sensor once and
 * becomes ready again two simulation steps later. No game data or SDK. */
#include <stdio.h>

enum { STEPS = 7, SENSOR = 5 };
enum Mode { INDEPENDENT, DRAW_GATED, IMAGE_INDEXED };

static const unsigned pose[STEPS] = {0, 0, 1, 2, 3, 3, 3};
static const unsigned reach[] = {2, 5, 9, 3};
static const unsigned image[][4] = {
    {0, 1, 2, 3},  /* one image per pose */
    {0, 0, 1, 1},  /* two adjacent poses share each image */
    {0, 0, 0, 0}   /* fixed indicator */
};

static void run(unsigned sheet, unsigned draws, enum Mode mode)
{
    char events[STEPS + 1] = {0};
    char output[2 * STEPS + 1] = {0};
    unsigned next = 0;
    unsigned ready_at = STEPS;
    for (unsigned t = 0; t < STEPS; ++t) {
        unsigned p = pose[t];
        unsigned id = image[sheet][p];
        unsigned copies = draws % 3;
        draws /= 3;

        /* Two deliberately broken couplings make the test falsifiable. */
        unsigned extent = reach[mode == IMAGE_INDEXED ? id : p];
        int sample = mode != DRAW_GATED || copies != 0;
        events[t] = '.';
        if (sample && extent > SENSOR && ready_at == STEPS) {
            events[t] = 'T';
            ready_at = t + 2;
        } else if (t == ready_at) {
            events[t] = 'R';
        }
        for (unsigned i = 0; i < copies; ++i)
            output[next++] = (char)('a' + id);
    }
    printf("%s:%s\n", events, output);
}

int main(void)
{
    unsigned patterns = 1;
    for (unsigned i = 0; i < STEPS; ++i)
        patterns *= 3;
    for (unsigned sheet = 0; sheet < sizeof image / sizeof image[0]; ++sheet)
        for (unsigned draws = 0; draws < patterns; ++draws)
            run(sheet, draws, INDEPENDENT);

    /* Base-three digits, earliest first. 1093 draws once at every step. */
    run(0, 1093 - 27, DRAW_GATED); /* skip the single extended pose */
    run(2, 1093, IMAGE_INDEXED);   /* lose reach by collapsing images */
    return ferror(stdout) ? 1 : 0;
}
