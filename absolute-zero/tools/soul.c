/* Character packages from the command line. */
#include "donor.h"
#include "extract.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int usage(void)
{
    fputs("soul extract TRILOGY.z64 FOLDER [ID ...]  packages of the fighters that the program knows\n", stderr);
    return 2;
}

static int extract(int count, char **arg)
{
    size_t size = 0;
    uint8_t *donor = soul_load(arg[0], DONOR_SIZE, &size);
    int bad = 0;
    if (donor) donor_order(donor, size);
    const char *reason = donor ? donor_check(donor, size) : "The image can't be read.";
    if (reason) {
        fprintf(stderr, "%s: %s\n", arg[0], reason);
        free(donor);
        return 1;
    }
    for (unsigned i = 0; extract_id(i); ++i) {
        char error[SOUL_REASON];
        bool wanted = count == 2;
        for (int k = 2; k < count; ++k) wanted |= !strcmp(arg[k], extract_id(i));
        if (!wanted) continue;
        const bool good = extract_character(donor, i, arg[1], error);
        printf("%s: %s\n", extract_id(i), good ? "ready" : error);
        bad |= !good;
    }
    free(donor);
    return bad;
}

int main(int count, char **arg)
{
    if (count >= 4 && !strcmp(arg[1], "extract")) return extract(count - 2, arg + 2);
    return usage();
}
