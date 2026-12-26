/* Character packages from the command line. */
#include "character.h"
#include "donor.h"
#include "extract.h"
#include "merge.h"
#include "poses.h"
#include "roster.h"
#include "starter.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int usage(void)
{
    fputs("soul extract TRILOGY.z64 FOLDER [ID ...]  packages of the fighters that the program knows, in place of older ones\n"
          "soul import TRILOGY.z64 FOLDER           the same as the application does it: new ones and updates, but nobody that you changed\n"
          "soul new FOLDER ID [NAME]                a character to begin with, without any image\n"
          "soul poses FOLDER ...                    makes the poses that a package's poses.json asks for\n"
          "soul list FOLDER                         who is installed there, and where each comes from\n"
          "soul check PACKAGE ...                    reads folders or .soul files as the game does\n"
          "soul numbers PACKAGE ...                  what earlier_files.inc says of packages as an import left them\n"
          "soul pack FOLDER FILE.soul                one file of a folder\n",
          stderr);
    return 2;
}

static uint8_t *trilogy(const char *path)
{
    size_t size = 0;
    uint8_t *donor = soul_load(path, DONOR_SIZE, &size);
    if (donor) donor_order(donor, size);
    const char *reason = donor ? donor_check(donor, size) : "The image can't be read.";
    if (!reason) return donor;
    fprintf(stderr, "%s: %s\n", path, reason);
    free(donor);
    return NULL;
}

static int import(const char *image, const char *folder)
{
    char error[SOUL_REASON];
    Roster roster;
    uint8_t *donor = trilogy(image);
    if (!donor) return 1;
    roster_open(&roster, folder);
    RosterImport done;
    const bool good = roster_import(&roster, donor, folder, true, &done, error);
    roster_close(&roster);
    free(donor);
    if (!good) fprintf(stderr, "%s\n", error);
    printf("%u new, %u updated, %u updated with your changes in them, %u changed by you and left as they are\n", done.fresh, done.renewed, done.merged, done.stayed);
    return !good;
}

static int extract(int count, char **arg)
{
    uint8_t *donor = trilogy(arg[0]);
    int bad = 0;
    if (!donor) return 1;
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

/* For earlier_files.inc: files of packages as an import wrote them, but the
 * fighter's own pictures. The list has those of them that changed later. */
static int numbers(int count, char **arg)
{
    for (int i = 0; i < count; ++i) {
        char error[SOUL_REASON];
        SoulPackage p;
        if (!soul_open(&p, arg[i], error)) return fprintf(stderr, "%s: %s\n", arg[i], error), 1;
        printf("/* %s */\n", p.id);
        for (unsigned k = 0; k < soul_count(&p); ++k) {
            const char *name = soul_name(&p, k);
            size_t size;
            if (!strncmp(name, "sprites/", 8) || !strncmp(name, "icons/", 6) || !strcmp(name, EXTRACT_RECORD)) continue;
            uint8_t *data = soul_read(&p, name, &size, error);
            if (data) printf("0x%016" PRIx64 ",\n", merge_number(p.id, name, data, size));
            free(data);
        }
        soul_close(&p);
    }
    return 0;
}

static int poses(int count, char **arg)
{
    int bad = 0;
    for (int i = 0; i < count; ++i) {
        char error[SOUL_REASON];
        const bool good = poses_make(arg[i], error);
        printf("%s: %s\n", arg[i], good ? "ready" : error);
        bad |= !good;
    }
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

static int list(const char *folder)
{
    Roster roster;
    roster_open(&roster, folder);
    for (unsigned i = 0; i < roster.count; ++i) {
        const RosterMember *m = &roster.member[i];
        SoulPackage package;
        char error[SOUL_REASON];
        uint64_t digest = 0;
        if (soul_open(&package, m->file.path, error)) {
            digest = soul_digest(&package, EXTRACT_RECORD);
            soul_close(&package);
        }
        printf("%-18s %016" PRIx64 " %s%s%s\n", *m->file.id ? m->file.id : m->file.name, digest, m->origin.fighter < 0 ? "own" : m->origin.changed ? "changed" : "imported",
               m->origin.older ? " older" : "", *m->file.error ? " damaged" : "");
    }
    roster_close(&roster);
    return 0;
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
    if (count == 4 && !strcmp(arg[1], "import")) return import(arg[2], arg[3]);
    if ((count == 4 || count == 5) && !strcmp(arg[1], "new")) return start(arg[2], arg[3], arg[count - 1]);
    if (count >= 3 && !strcmp(arg[1], "poses")) return poses(count - 2, arg + 2);
    if (count == 3 && !strcmp(arg[1], "list")) return list(arg[2]);
    if (count >= 3 && !strcmp(arg[1], "check")) return check(count - 2, arg + 2);
    if (count >= 3 && !strcmp(arg[1], "numbers")) return numbers(count - 2, arg + 2);
    if (count == 4 && !strcmp(arg[1], "pack")) return pack(arg[2], arg[3]);
    return usage();
}
