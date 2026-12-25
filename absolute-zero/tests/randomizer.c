/* The seeds of the Randomizer against those of the reference, without any
 * game data. The digests come from tests/randomizer_reference.py. With
 * --print this writes the same lines for it to compare, and with --image the
 * image that a seed makes of the owner's, which has to stay private. */
#include "cartridge.h"
#include "choices.h"
#include "donor.h"
#include "hub.h"
#include "map.h"
#include "voice.h"
#include <byward/sha256.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    unsigned options, first, count;
    const char *digest;
} Known;
static const Known known[] = {
#include "randomizer_known.inc"
};
#define CHECK(x) \
    if (!(x)) return fprintf(stderr, "line %d: %s\n", __LINE__, #x), 1

/* The bits of `options` name every combination that a plan depends on. */
static PlanOptions combination(unsigned options, unsigned number)
{
    PlanOptions o = {.powers = options & 1, .clears = options & 2, .beatable = options & 4,
                     .shuffle_powers = options & 8, .enemies = options & 16,
                     .required = (int)(options >> 5) - 1};
    Sha s;
    uint8_t digest[32];
    char text[32];
    snprintf(text, sizeof text, "seed %u", number);
    sha_init(&s);
    sha_add(&s, (const uint8_t *)text, (uint32_t)strlen(text));
    sha_end(&s, digest);
    for (int i = 0; i < 8; ++i) snprintf(o.seed + 2 * i, 3, "%02X", digest[i]);
    return o;
}

static unsigned line(const PlanOptions *o, const Plan *p, char *text, unsigned size)
{
    unsigned n = (unsigned)snprintf(text, size, "%s %u %d", o->seed, p->attempt, p->required_xp);
    for (unsigned i = 0; i < p->count; ++i) n += (unsigned)snprintf(text + n, size - n, " %s", reward_info[p->at[i]].key);
    for (unsigned i = 0; i < p->count; ++i) n += (unsigned)snprintf(text + n, size - n, " %u", p->sphere[i] > 0);
    for (unsigned i = 0; i < POWERS; ++i) n += (unsigned)snprintf(text + n, size - n, " %u", p->order[i]);
    for (unsigned i = 0; i < ENEMY_RECORDS; ++i) n += (unsigned)snprintf(text + n, size - n, " %u", p->enemy[i]);
    return n + (unsigned)snprintf(text + n, size - n, "\n");
}

/* The eight stages' maps, one line of hexadecimal cells for each. */
static int write_maps(const char *rom)
{
    FILE *f = fopen(rom, "rb");
    uint8_t *clean = malloc(ROM_SIZE);
    CHECK(f && clean && fread(clean, 1, ROM_SIZE, f) == ROM_SIZE);
    fclose(f);
    CHECK(cartridge_authentic(clean, ROM_SIZE));
    for (int i = 0; i < WORLD_STAGES; ++i) {
        StageMap m;
        CHECK(map_open(&m, clean, world_stages[i].number));
        printf("%d %d %d %d %d ", m.stage, m.x, m.y, m.width, m.height);
        for (int j = 0; j < m.width * m.height; ++j) printf("%x", m.cells[j]);
        putchar('\n');
        map_close(&m);
    }
    free(clean);
    return 0;
}

/* A run written down and read again is the same run, and a damaged one is
 * refused as a whole. */
static int run_files(void)
{
    static char text[4096], again[4096];
    Choices c, d;
    Progress a, b;
    RunOptions o;
    choices_default(&c);
    strcpy(c.seed, "Kuai Liang = 1");
    c.value[CHOICE_REQUIRED] = 11;
    c.value[CHOICE_ENEMIES] = 1;
    choices_run(&c, &o);
    CHECK(o.plan.required == REQUIRED_BY_SEED && o.lives == 5 && strlen(o.plan.seed) == SEED_LENGTH);
    run_new(&o, &a);
    a.collected[3] = 0x5a;
    a.stage = 8;
    a.box[3][9] = (int8_t)reward_info[SHIELD].item;
    a.owed_count = 2;
    a.owed[1] = 91;
    a.steps = 123456;
    size_t n = run_write(&c, &a, text, sizeof text);
    CHECK(n < sizeof text && run_write(&c, &a, NULL, 0) == n);
    choices_default(&d);
    d.value[CHOICE_MAP] = 0;
    CHECK(run_read(&d, &b, text) && !memcmp(&a, &b, sizeof a) && !strcmp(c.seed, d.seed) && !d.value[CHOICE_MAP]);
    CHECK(run_write(&d, &b, again, sizeof again) == n && !strcmp(text, again));
    static const char *const damage[][2] = {{"version=1", "version=2"}, {"box4=-1,", "box4=-1;"}, {"found=0", "found=x"},
                                            {"owed1=91", "owed1=99"},   {"steps=", "stepz="},     {"lives=5", "lives=0"},
                                            {"box1=9", "box1=17"}};
    unsigned refused = 0;
    for (unsigned i = 0; i < sizeof damage / sizeof *damage; ++i) {
        strcpy(again, text);
        char *at = strstr(again, damage[i][0]);
        if (!at) continue;
        memmove(at + strlen(damage[i][1]), at + strlen(damage[i][0]), strlen(at + strlen(damage[i][0])) + 1);
        memcpy(at, damage[i][1], strlen(damage[i][1]));
        CHECK(!run_read(&d, &b, again));
        ++refused;
    }
    CHECK(refused >= 6);
    /* Any cut in the text, too. */
    for (size_t i = 0; i + 1 < n; i += 7) {
        memcpy(again, text, i);
        again[i] = 0;
        CHECK(!run_read(&d, &b, again) || i > n - 12);
    }
    return 0;
}

/* The story has a character, settings and saves of its own. */
static int story_walk(Hub *h, const Roster *roster)
{
    char label[40], value[40];
    hub_roster(h, roster);
    const Choices before = h->draft;
    hub_enter(h, HUB_TALE);
    CHECK(h->count == 4 && h->rows[0].item == ROW_FRESH && choices_original(&h->tale) && !hub_imports(h));
    hub_row_text(h, 0, label, sizeof label, value, sizeof value);
    CHECK(!strcmp(label, "Start"));
    h->tale.value[CHOICE_DIFFICULTY] = 2;
    hub_nav(h, HUB_RIGHT);
    CHECK(h->tale.value[CHOICE_DIFFICULTY] == 3 && hub_take(h) == HUB_SAVE);
    hub_nav(h, HUB_ACCEPT);
    CHECK(hub_take(h) == HUB_STORY && !h->resume);
    h->saved[0] = "Wind";
    hub_enter(h, HUB_TALE);
    hub_row_text(h, 0, label, sizeof label, value, sizeof value);
    CHECK(h->count == 5 && !strcmp(value, "Wind"));
    hub_nav(h, HUB_ACCEPT);
    CHECK(hub_take(h) == HUB_STORY && h->resume);
    /* The other character, and back to the first. */
    h->selected = 2;
    hub_nav(h, HUB_ACCEPT);
    CHECK(h->screen == HUB_ROSTER && !hub_manages(h) && hub_take(h) == HUB_LOOK && h->selected == 0);
    hub_nav(h, HUB_DOWN);
    hub_nav(h, HUB_ACCEPT);
    CHECK(hub_take(h) == HUB_SAVE && h->tale.value[CHOICE_FIGHTER] == 1 && !choices_original(&h->tale));
    hub_nav(h, HUB_BACK);
    hub_nav(h, HUB_LEFT);
    CHECK(hub_take(h) == HUB_SAVE && choices_original(&h->tale));
    /* Each setting makes it another game except the difficulty and the slot. */
    hub_nav(h, HUB_DOWN);
    hub_nav(h, HUB_ACCEPT);
    CHECK(h->screen == HUB_SETTINGS && h->rows[1].item == ROW_SLOT);
    for (int i = 0; h->rows[i].item != ROW_BACK; ++i) {
        const Choices kept = h->tale;
        const int choice = h->rows[i].choice;
        h->selected = i;
        CHECK(choice != CHOICE_AFTER && choice != CHOICE_STORY && choice != CHOICE_FIGHTER);
        if (!hub_row_open(h, i)) continue;
        hub_nav(h, HUB_ACCEPT);
        CHECK(hub_take(h) == HUB_SAVE && choices_original(&h->tale) == (i < 2));
        h->tale = kept;
        hub_enter(h, HUB_TALE);
        h->selected = h->count - 2;
        hub_nav(h, HUB_ACCEPT);
    }
    CHECK(h->slot == 1);
    hub_enter(h, HUB_TALE);
    CHECK(h->rows[0].item == ROW_FRESH);
    /* Each slot keeps its character and settings. The difficulty is for both. */
    h->tale.value[CHOICE_FIGHTER] = h->tale.value[CHOICE_TURN] = 1;
    h->tale.value[CHOICE_DIFFICULTY] = 4;
    hub_swap(h);
    CHECK(!h->slot && choices_original(&h->tale) && h->tale.value[CHOICE_DIFFICULTY] == 4);
    hub_swap(h);
    CHECK(h->slot == 1 && h->tale.value[CHOICE_FIGHTER] == 1 && h->tale.value[CHOICE_TURN]);
    hub_swap(h);
    CHECK(!memcmp(&before, &h->draft, sizeof before));
    return 0;
}

static int hub_walk(void)
{
    static Hub h;
    char label[40], value[40];
    hub_open(&h);
    hub_enter(&h, HUB_HOME);
    CHECK(h.screen == HUB_HOME && h.count == 4);
    hub_nav(&h, HUB_ACCEPT); /* a new run asks for a seed first */
    CHECK(h.screen == HUB_NEW && hub_take(&h) == HUB_SEED);
    hub_nav(&h, HUB_DOWN);
    hub_nav(&h, HUB_ACCEPT);
    CHECK(h.typing);
    hub_type(&h, ' ');
    hub_type(&h, 'I');
    hub_type(&h, 'c');
    hub_type(&h, 'f');
    hub_type(&h, 8);
    hub_type(&h, 'e');
    hub_nav(&h, HUB_ACCEPT);
    CHECK(!h.typing && !strcmp(h.draft.seed, "Ice"));
    /* The rules, from here and from the settings. Every row changes and shows its value. */
    hub_nav(&h, HUB_DOWN);
    hub_nav(&h, HUB_ACCEPT);
    CHECK(h.screen == HUB_RULES && h.count == RUN_CHOICES + 1);
    for (int i = 0; i < h.count; ++i) {
        h.selected = i;
        for (int j = 0; j < 14; ++j) hub_nav(&h, HUB_RIGHT);
        hub_row_text(&h, i, label, sizeof label, value, sizeof value);
        CHECK(*label && (*value || !hub_row_steps(&h, i)));
        for (int j = 0; j < 14; ++j) hub_nav(&h, HUB_LEFT);
        if (h.rows[i].item == ROW_CHOICE) {
            const ChoiceInfo *c = &choice_info[h.rows[i].choice];
            CHECK(h.draft.value[h.rows[i].choice] == c->low || c->high == c->low + 1);
        }
    }
    CHECK(hub_take(&h) == HUB_SAVE);
    hub_nav(&h, HUB_BACK);
    CHECK(h.screen == HUB_NEW && h.rows[h.selected].item == ROW_RULES);
    h.selected = 0;
    hub_nav(&h, HUB_ACCEPT);
    CHECK(hub_take(&h) == HUB_BEGIN);

    /* As the desk does. */
    RunOptions o;
    choices_default(&h.draft);
    h.rules = h.draft;
    strcpy(h.rules.seed, "Ice");
    choices_run(&h.rules, &o);
    CHECK(plan_make(&o.plan, &h.plan));
    run_new(&o, &h.run);
    h.have_run = true;
    hub_enter(&h, HUB_HOME);
    CHECK(h.rows[0].item == ROW_CONTINUE);
    hub_nav(&h, HUB_ACCEPT);
    CHECK(h.screen == HUB_MAP);
    unsigned total = 0, open = 0;
    for (int i = 0; i < WORLD_STAGES; ++i) {
        const StageCount n = hub_count(&h, i);
        total += n.places;
        open += n.open;
    }
    CHECK(total == PLACES_WITH_CLEARS && open);
    hub_nav(&h, HUB_DOWN);
    hub_nav(&h, HUB_LEFT);
    hub_nav(&h, HUB_ACCEPT);
    CHECK(h.stage == 7 && hub_take(&h) == HUB_ENTER);
    hub_nav(&h, HUB_DOWN);
    CHECK(h.selected == 0 && h.rows[0].item == ROW_ROSTER);
    hub_nav(&h, HUB_BACK);
    CHECK(h.screen == HUB_HOME && h.rows[h.selected].item == ROW_CONTINUE);
    h.selected = 2;
    /* Nobody else before a character is installed. */
    CHECK(h.rows[2].item == ROW_ROSTER);
    hub_nav(&h, HUB_RIGHT);
    CHECK(!h.draft.value[CHOICE_FIGHTER] && *h.notice && !hub_take(&h));
    static RosterMember members[3] = {{.file = {.id = "ada", .name = "Ada"}, .origin = {-1, true, false}}, {.file = {.id = "zoe", .name = "Zoe"}, .origin = {-1, true, false}},
                                      {.file = {.name = "broken", .error = "no manifest"}}};
    const Roster roster = {members, 3, 2}, fewer = {members + 1, 2, 1};
    hub_roster(&h, &roster);
    h.draft.value[CHOICE_ATTACK] = h.draft.value[CHOICE_SPECIALS] = 1;
    choice_step(&h.draft, CHOICE_JUMP, 1);
    CHECK(h.draft.value[CHOICE_JUMP]);
    hub_nav(&h, HUB_RIGHT);
    CHECK(h.draft.value[CHOICE_FIGHTER] == 1 && !h.draft.value[CHOICE_SPECIALS] && !h.draft.value[CHOICE_JUMP]);
    CHECK(hub_take(&h) == HUB_SAVE);
    /* The characters' own screen: Sub-Zero, two and a damaged one. */
    hub_nav(&h, HUB_ACCEPT);
    CHECK(h.screen == HUB_ROSTER && hub_take(&h) == HUB_LOOK && hub_member(&h, h.selected) == &members[0]);
    hub_nav(&h, HUB_DOWN);
    hub_nav(&h, HUB_ACCEPT);
    CHECK(hub_take(&h) == HUB_SAVE && choices_character(&h.draft) == &members[1]);
    hub_nav(&h, HUB_DOWN);
    CHECK(!hub_row_open(&h, h.selected));
    hub_nav(&h, HUB_ACCEPT);
    CHECK(!hub_take(&h) && !h.good && *h.notice && choices_character(&h.draft) == &members[1]);
    /* The files name him, also with the numbers of older ones. */
    char text[2048];
    Choices read = {.roster = &roster};
    CHECK(choices_write(&h.draft, RUN_CHOICES, CHOICE_COUNT, text, sizeof text) < sizeof text && strstr(text, "fighter=zoe\n"));
    CHECK(choices_read(&read, RUN_CHOICES, CHOICE_COUNT, text) && choices_character(&read) == &members[1]);
    CHECK(choices_read(&read, RUN_CHOICES, CHOICE_COUNT, "fighter=nobody\n") && !choices_character(&read));
    /* Somebody who isn't there stays chosen, in the file too, until he comes or another one is picked. */
    CHECK(!strcmp(choices_absent(&read), "nobody") && choices_write(&read, CHOICE_FIGHTER, CHOICE_FIGHTER + 1, text, sizeof text) &&
          !strcmp(text, "fighter=nobody\n"));
    choices_roster(&read, &fewer);
    CHECK(!strcmp(choices_absent(&read), "nobody"));
    choice_step(&read, CHOICE_FIGHTER, 1);
    CHECK(!choices_absent(&read) && !choices_character(&read));
    CHECK(choices_read(&read, RUN_CHOICES, CHOICE_COUNT, "fighter=4\n") && !strcmp(choices_absent(&read), "Cyber Smoke"));
    CHECK(choices_read(&read, RUN_CHOICES, CHOICE_COUNT, "fighter=ada\n") && choices_absent(&read));
    choices_roster(&read, &roster);
    CHECK(!choices_absent(&read) && choices_character(&read) == &members[0]);
    /* The one in Scorpion's place is kept the same way, but not missed. */
    choice_step(&read, CHOICE_RIVAL, 1);
    CHECK(choices_rival(&read) == &members[0] && choices_character(&read) == &members[0] && !choices_original(&read));
    CHECK(choices_write(&read, CHOICE_RIVAL, CHOICE_RIVAL + 1, text, sizeof text) && !strcmp(text, "rival=ada\n"));
    choices_roster(&read, &fewer);
    CHECK(!choices_rival(&read) && choices_write(&read, CHOICE_RIVAL, CHOICE_RIVAL + 1, text, sizeof text) && !strcmp(text, "rival=\n"));
    choices_roster(&read, &roster);
    CHECK(choices_read(&read, RUN_CHOICES, CHOICE_COUNT, "rival=zoe\nfighter=ada\n") && choices_rival(&read) == &members[1]);
    CHECK(choices_read(&read, RUN_CHOICES, CHOICE_COUNT, "rival=nobody\n") && !choices_rival(&read) && !choices_absent(&read));
    strcpy(members[0].file.id, "sektor");
    CHECK(choices_read(&read, RUN_CHOICES, CHOICE_COUNT, "fighter=1\n") && choices_character(&read) == &members[0]);
    hub_nav(&h, HUB_DOWN);
    CHECK(h.rows[h.selected].item == ROW_BACK && h.count == 5);
    hub_nav(&h, HUB_UP);
    /* Another folder: he keeps his place by name, or it is absent. */
    hub_roster(&h, &fewer);
    CHECK(h.draft.value[CHOICE_FIGHTER] == 1 && choices_character(&h.draft) == &members[1] && h.selected == 1);
    hub_roster(&h, NULL);
    CHECK(!h.draft.value[CHOICE_FIGHTER] && !strcmp(choices_absent(&h.draft), "zoe") && h.count == 2);
    hub_nav(&h, HUB_BACK);
    CHECK(h.screen == HUB_HOME && h.rows[h.selected].item == ROW_ROSTER);
    hub_nav(&h, HUB_BACK);
    CHECK(hub_take(&h) == HUB_CLOSE);
    if (story_walk(&h, &roster)) return 1;
    /* S.O.U.L.: two ways to import, and the list with what manages it. */
    hub_enter(&h, HUB_SOUL);
    CHECK(h.count == 3 && !hub_take(&h) && hub_imports(&h));
    hub_nav(&h, HUB_ACCEPT);
    CHECK(h.screen == HUB_IMPORT && h.count == 3 && hub_imports(&h));
    hub_nav(&h, HUB_ACCEPT);
    CHECK(hub_take(&h) == HUB_IMAGE);
    hub_nav(&h, HUB_DOWN);
    hub_nav(&h, HUB_ACCEPT);
    CHECK(hub_take(&h) == HUB_PACKAGE);
    hub_nav(&h, HUB_DOWN);
    hub_nav(&h, HUB_ACCEPT);
    CHECK(h.screen == HUB_SOUL && h.rows[h.selected].item == ROW_IMPORT);
    hub_nav(&h, HUB_DOWN);
    hub_nav(&h, HUB_ACCEPT);
    CHECK(h.screen == HUB_ROSTER && hub_take(&h) == HUB_LOOK && h.count == 7 && h.rows[4].item == ROW_EXAMPLE && hub_imports(&h));
    /* It shows who plays where, and choosing belongs to the two ways to play. */
    hub_row_text(&h, 0, label, sizeof label, value, sizeof value);
    CHECK(!strcmp(value, "In several modes")); /* the story and Archipelago */
    hub_nav(&h, HUB_DOWN);
    hub_nav(&h, HUB_ACCEPT);
    CHECK(!hub_take(&h) && !h.tale.value[CHOICE_FIGHTER] && h.screen == HUB_MEMBER);
    /* Somebody's own package can only be deleted, and after a question. */
    CHECK(h.count == 2 && h.rows[0].item == ROW_DELETE && hub_target(&h) == &roster.member[0]);
    hub_nav(&h, HUB_ACCEPT);
    CHECK(h.screen == HUB_SURE && h.rows[0].item == ROW_BACK && !hub_take(&h));
    hub_nav(&h, HUB_ACCEPT);
    CHECK(h.screen == HUB_MEMBER && !hub_take(&h));
    /* One from the image can come again: at once as long as nobody changed him. */
    roster.member[0].origin = (RosterOrigin){.older = true};
    hub_nav(&h, HUB_BACK);
    hub_nav(&h, HUB_ACCEPT);
    CHECK(h.count == 3 && h.rows[0].item == ROW_AGAIN);
    hub_nav(&h, HUB_ACCEPT);
    CHECK(h.screen == HUB_MEMBER && hub_take(&h) == HUB_AGAIN);
    roster.member[0].origin.changed = true;
    hub_nav(&h, HUB_ACCEPT);
    CHECK(h.screen == HUB_SURE && !hub_take(&h));
    hub_nav(&h, HUB_DOWN);
    hub_nav(&h, HUB_ACCEPT);
    CHECK(h.screen == HUB_MEMBER && hub_take(&h) == HUB_AGAIN);
    hub_nav(&h, HUB_BACK);
    /* An update is offered for the older ones that nobody changed. */
    hub_enter(&h, HUB_SOUL);
    CHECK(h.count == 3);
    roster.member[0].origin.changed = false;
    hub_enter(&h, HUB_SOUL);
    CHECK(h.count == 4 && h.rows[2].item == ROW_UPDATE);
    h.selected = 2;
    hub_nav(&h, HUB_ACCEPT);
    CHECK(hub_take(&h) == HUB_UPDATE);
    roster.member[0].origin = (RosterOrigin){.fighter = -1, .changed = true};
    hub_enter(&h, HUB_SOUL);
    hub_nav(&h, HUB_DOWN);
    hub_nav(&h, HUB_ACCEPT);
    hub_take(&h);
    hub_nav(&h, HUB_BACK);
    CHECK(h.screen == HUB_SOUL && h.rows[h.selected].item == ROW_ROSTER && !hub_take(&h));
    hub_nav(&h, HUB_BACK);
    CHECK(h.screen == HUB_SOUL && hub_take(&h) == HUB_CLOSE);
    /* Every screen has the way back in a row, and it leads out of the door. */
    static const HubScreen doors[] = {HUB_HOME, HUB_TALE, HUB_SOUL};
    for (int i = 0; i < 3; ++i) {
        hub_enter(&h, doors[i]);
        const int rows = h.count;
        for (int j = 0; j < rows; ++j) {
            hub_enter(&h, doors[i]);
            h.selected = j;
            hub_nav(&h, HUB_ACCEPT);
            hub_take(&h);
            if (h.screen == doors[i]) continue;
            CHECK(h.rows[h.count - 1].item == ROW_BACK);
            h.selected = h.count - 1;
            hub_nav(&h, HUB_ACCEPT);
            CHECK(h.screen == doors[i] && h.selected == j);
        }
    }
    return 0;
}

/* The seeds and voices of the reference (temple_intro_audio.py). */
static int voices(void)
{
    static const char *const seeds[VOICES] = {"000000000000000B", "0000000000000003", "0000000000000002", "0000000000000007",
                                              "0000000000000000", "0000000000000010", "0000000000000001", "000000000000000E",
                                              "0000000000000005", "0000000000000009", "000000000000001F"};
    for (int i = 0; i < VOICES; ++i) CHECK(voice_of_seed(seeds[i]) == i);
    return 0;
}

/* The three byte orders of an image. */
static int byte_orders(void)
{
    static const uint8_t straight[8] = {0x80, 0x37, 0x12, 0x40, 1, 2, 3, 4};
    uint8_t rom[3][8] = {{0x80, 0x37, 0x12, 0x40, 1, 2, 3, 4}, {0x37, 0x80, 0x40, 0x12, 2, 1, 4, 3}, {0x40, 0x12, 0x37, 0x80, 4, 3, 2, 1}};
    for (int i = 0; i < 3; ++i) {
        donor_order(rom[i], 8);
        CHECK(!memcmp(rom[i], straight, 8));
    }
    return 0;
}

/* Every seventh color in every outfit, digested as the reference's own code
 * makes them (patches/palette.py and fighter_import/outfit.py). */
static int outfits(void)
{
    static const uint32_t digests[] = {[OWN_SUBZERO] = 0xa9dff2cd, [OWN_RED] = 0x85913a22, [OWN_GREEN] = 0xa22f99a6, [OWN_BLUE] = 0xfac3a5e};
    static const int modes[] = {1, 2, 3, 4, 5, 6, 7, OUTFIT_HUE};
    for (int own = 0; own < 4; ++own) {
        uint32_t digest = 0x811c9dc5;
        for (int m = 0; m < 8; ++m)
            for (unsigned c = 0; c < 65536; c += 7) {
                const Outfit outfit = {modes[m], 200};
                const uint16_t now = outfit_color(&outfit, (OwnColor)own, (uint16_t)c);
                digest = (digest ^ now >> 8) * 0x01000193;
                digest = (digest ^ (now & 255)) * 0x01000193;
            }
        CHECK(digest == digests[own]);
    }
    const double hue = outfit_seed_hue("0123456789ABCDEF");
    CHECK(hue > 326.164571683 && hue < 326.164571684);
    return 0;
}

static int write_image(const char *rom, unsigned options, unsigned number, const char *out)
{
    FILE *f = fopen(rom, "rb");
    uint8_t *clean = malloc(ROM_SIZE);
    CHECK(f && clean && fread(clean, 1, ROM_SIZE, f) == ROM_SIZE);
    fclose(f);
    CHECK(cartridge_authentic(clean, ROM_SIZE));
    const PlanOptions o = combination(options, number);
    Plan plan;
    CHECK(plan_make(&o, &plan));
    Image image = image_open(clean);
    CHECK(image.data);
    image_plan(&image, &o, &plan);
    if (*image.error) fprintf(stderr, "%s\n", image.error);
    CHECK(!*image.error && (f = fopen(out, "wb")));
    CHECK(fwrite(image.data, 1, IMAGE_SIZE, f) == IMAGE_SIZE && !fclose(f));
    free(image.data);
    free(clean);
    return 0;
}

int main(int argc, char **argv)
{
    static char text[8192];
    if (argc == 6 && !strcmp(argv[1], "--image"))
        return write_image(argv[2], (unsigned)atoi(argv[3]), (unsigned)atoi(argv[4]), argv[5]);
    if (argc == 3 && !strcmp(argv[1], "--maps")) return write_maps(argv[2]);
    if (argc == 5 && !strcmp(argv[1], "--print")) {
        unsigned options, first, count;
        if (sscanf(argv[2], "%u", &options) != 1 || sscanf(argv[3], "%u", &first) != 1 || sscanf(argv[4], "%u", &count) != 1) return 2;
        for (unsigned i = first; i < first + count; ++i) {
            const PlanOptions o = combination(options, i);
            Plan plan;
            CHECK(plan_make(&o, &plan));
            line(&o, &plan, text, sizeof text);
            fputs(text, stdout);
        }
        return 0;
    }
    for (unsigned k = 0; k < sizeof known / sizeof *known; ++k) {
        Sha s;
        uint8_t digest[32];
        char hex[65];
        sha_init(&s);
        for (unsigned i = known[k].first; i < known[k].first + known[k].count; ++i) {
            const PlanOptions o = combination(known[k].options, i);
            Plan plan;
            CHECK(plan_make(&o, &plan));
            sha_add(&s, (const uint8_t *)text, line(&o, &plan, text, sizeof text));
            CHECK(plan_describe(&o, &plan, text, sizeof text) < sizeof text);
        }
        sha_end(&s, digest);
        for (int i = 0; i < 32; ++i) snprintf(hex + 2 * i, 3, "%02x", digest[i]);
        if (strcmp(hex, known[k].digest)) {
            fprintf(stderr, "options %u: %s\n", known[k].options, hex);
            return 1;
        }
    }
    char seed[SEED_LENGTH + 1];
    seed_from_text("0123456789abcdef", seed);
    CHECK(!strcmp(seed, "0123456789ABCDEF"));
    seed_from_text("Kuai Liang", seed);
    CHECK(strlen(seed) == SEED_LENGTH && strspn(seed, "0123456789ABCDEF") == SEED_LENGTH);
    CHECK(clear_place(9) < 0 && places[clear_place(4)].stage == 4);
    for (int i = 0; i < REWARDS; ++i) CHECK(reward_info[i].item < 0 || reward_of_item(reward_info[i].item) == (Reward)i);
    if (run_files() || hub_walk() || outfits() || byte_orders() || voices()) return 1;
    puts("randomizer: seeds as in the reference");
    return 0;
}
