/* Character packages from the command line. */
#include "character.h"
#include "donor.h"
#include "extract.h"
#include "starter.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int usage(void)
{
    fputs("soul extract TRILOGY.z64 FOLDER [ID ...]  packages of the fighters that the program knows\n"
          "soul new FOLDER ID [NAME]                a character to begin with, without any image\n"
          "soul check PACKAGE ...                    reads folders or .soul files as the game does\n"
          "soul pack FOLDER FILE.soul                one file of a folder\n",
          stderr);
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

static int check(int count, char **arg)
{
    int bad = 0;
    for (int i = 0; i < count; ++i) {
        char error[SOUL_REASON];
        Character *c = character_open(arg[i], error);
        if (c) printf("%s: %s, %u moves, %u animations of %u pictures, %u sounds\n", arg[i], c->name, c->moves, c->animations, c->sprites, c->sounds);
        else fprintf(stderr, "%s: %s\n", arg[i], error);
        bad |= !c;
        character_close(c);
    }
    return bad;
}

static int pack(const char *folder, const char *file)
{
    char error[SOUL_REASON];
    SoulPackage package;
    Character *c = character_open(folder, error); /* only what works goes into one */
    bool good = c && soul_open(&package, folder, error);
    if (good) {
        good = soul_pack(&package, file, error);
        soul_close(&package);
    }
    character_close(c);
    if (!good) fprintf(stderr, "%s: %s\n", folder, error);
    return !good;
}

static int start(const char *folder, const char *id, const char *name)
{
    char error[SOUL_REASON];
    const bool good = starter_write(folder, id, name, error);
    if (good) printf("%s/%s\n", folder, id);
    else fprintf(stderr, "%s\n", error);
    return !good;
}

int main(int count, char **arg)
{
    if (count >= 4 && !strcmp(arg[1], "extract")) return extract(count - 2, arg + 2);
    if ((count == 4 || count == 5) && !strcmp(arg[1], "new")) return start(arg[2], arg[3], arg[count - 1]);
    if (count >= 3 && !strcmp(arg[1], "check")) return check(count - 2, arg + 2);
    if (count == 4 && !strcmp(arg[1], "pack")) return pack(arg[2], arg[3]);
    return usage();
}
