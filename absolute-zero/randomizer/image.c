#include "image.h"
#include "cartridge.h"
#include "drawn.h"
#include "temple.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { FILES = 0xa5010, SLOT = 0x100000, RECORD = 0x30, NOP = 0 };

/* ---- Guarded edits ------------------------------------------------------ */

Image image_open(const uint8_t *rom)
{
    Image image = {.data = malloc(IMAGE_SIZE)};
    if (image.data) {
        memcpy(image.data, rom, ROM_SIZE);
        memset(image.data + ROM_SIZE, 0xff, IMAGE_SIZE - ROM_SIZE);
    }
    return image;
}

void image_fail(Image *image, const char *reason, uint32_t at)
{
    if (!*image->error) snprintf(image->error, sizeof image->error, "%s (%x)", reason, (unsigned)at);
}

static uint32_t get32(const uint8_t *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static void set32(uint8_t *p, uint32_t n)
{
    p[0] = (uint8_t)(n >> 24);
    p[1] = (uint8_t)(n >> 16);
    p[2] = (uint8_t)(n >> 8);
    p[3] = (uint8_t)n;
}

uint32_t image_word(const Image *image, uint32_t at)
{
    return at <= IMAGE_SIZE - 4 ? get32(image->data + at) : 0;
}

void image_put(Image *image, uint32_t at, uint32_t now)
{
    if (at > IMAGE_SIZE - 4) image_fail(image, "outside the image", at);
    if (!*image->error) set32(image->data + at, now);
}

void image_expect(Image *image, uint32_t at, uint32_t old, uint32_t now)
{
    if (image_word(image, at) != old) image_fail(image, "unexpected contents", at);
    image_put(image, at, now);
}

void image_file(const Image *image, uint32_t file, uint32_t *start, uint32_t *end)
{
    *start = image_word(image, FILES + 12 * file);
    *end = image_word(image, FILES + 12 * file + 4);
}

/* ---- Pictures of pickups ------------------------------------------------
 * A stage's file begins with a table of offsets, one per picture number. Each
 * leads to a list of frames, and each frame to pixels, either packed in the
 * file itself (kind 4) or by number in a stage's packed images. A reward from
 * another stage gets a new number after the stock file, with its frames
 * copied so that they need nothing else. */

typedef struct {
    Image *image;
    uint32_t start, size; /* the file that grows */
} Growing;

static uint32_t grow(Growing *g, const void *bytes, uint32_t size)
{
    while (g->size % 4) g->image->data[g->start + g->size++] = 0;
    const uint32_t at = g->size;
    if (size > SLOT || at > SLOT - size) {
        image_fail(g->image, "pictures don't fit", g->start);
        return 0;
    }
    if (bytes)
        memcpy(g->image->data + g->start + at, bytes, size);
    else
        memset(g->image->data + g->start + at, 0, size);
    g->size += size;
    return at;
}

/* Raw pixels as a kind 4 block without references: a control bit for every
 * byte, and an empty reference as the end. */
static uint32_t grow_pixels(Growing *g, const uint8_t *pixels, uint32_t count)
{
    const uint32_t control = (count + 8) / 8, total = 8 + control + count + 2;
    const uint32_t at = grow(g, NULL, total);
    if (!at) return 0;
    uint8_t *p = g->image->data + g->start + at;
    p[0] = (uint8_t)total;
    p[1] = (uint8_t)(total >> 8);
    p[2] = (uint8_t)(total >> 16);
    p[3] = 4;
    p[4] = (uint8_t)(4 + control);
    p[5] = (uint8_t)((4 + control) >> 8);
    p[6] = (uint8_t)((4 + control) >> 16);
    for (uint32_t i = 0; i < count; ++i) p[8 + i / 8] |= (uint8_t)(0x80 >> i % 8);
    memcpy(p + 8 + control, pixels, count);
    return at;
}

/* A stage's packed images: count, then {flags, width, height, number} and the
 * pixels of each. */
static const uint8_t *packed_pixels(const uint8_t *package, uint32_t size, uint32_t number, uint32_t *count)
{
    if (size < 8) return NULL;
    uint32_t at = 8;
    for (uint32_t n = get32(package); n; --n) {
        if (at + 12 > size) return NULL;
        const uint32_t width = package[at + 5] ? package[at + 5] : 256, height = (uint32_t)package[at + 6] << 8 | package[at + 7];
        const uint32_t bytes = width / (package[at] & 0x80 ? 2 : 1) * height;
        if (bytes > size - at - 12) return NULL;
        if (((uint32_t)package[at + 8] << 8 | package[at + 9]) == number) {
            *count = bytes;
            return package + at + 12;
        }
        at = (at + 12 + bytes + 3) & ~3u;
    }
    return NULL;
}

/* Append one reward's picture. Returns where its list of frames lies. */
static uint32_t grow_picture(Growing *g, const uint8_t *rom, Reward reward)
{
    const RewardInfo *info = &reward_info[reward];
    const WorldStage *donor = world_stage(info->donor_stage);
    const uint8_t *table = rom + FILES + 12 * donor->resources;
    const uint32_t from = get32(table), size = get32(table + 4) - from, frames = info->frames;
    const uint8_t *file = rom + from;
    const uint32_t number = get32(rom + places[donor->first + info->donor_index].record + 0x24);
    const uint32_t list = get32(file + 4 * number);
    uint8_t *package = NULL;
    uint32_t package_size = 0;
    if (list + 4 * frames + 8 > size || get32(file + list + 4 * frames + 4) != list) {
        image_fail(g->image, "unexpected picture", donor->resources);
        return 0;
    }
    if (info->package) {
        const uint8_t *row = rom + FILES + 12 * info->package;
        const uint32_t start = get32(row);
        package_size = get32(rom + start);
        package = malloc(package_size);
        if (!package) {
            image_fail(g->image, "no memory", package_size);
            return 0;
        }
        temple_unpack(rom, start, get32(row + 4) - start, package);
    }
    const uint32_t out = grow(g, NULL, 4 * frames + 8), records = grow(g, NULL, 0x14 * frames);
    uint8_t *base = g->image->data + g->start;
    for (uint32_t i = 0; i < frames && !*g->image->error; ++i) {
        const uint8_t *frame = file + get32(file + list + 4 * i);
        const uint32_t external = get32(frame + 4), inside = get32(frame + 8);
        const uint32_t record = records + 0x14 * i;
        uint32_t count = 0, pixels;
        if (external) {
            const uint8_t *raw = package ? packed_pixels(package, package_size, external, &count) : NULL;
            if (!raw) image_fail(g->image, "missing picture", external);
            pixels = raw ? grow_pixels(g, raw, count) : 0;
        } else {
            count = file[inside] | (uint32_t)file[inside + 1] << 8 | (uint32_t)file[inside + 2] << 16;
            if (count < 8 || inside + count > size) image_fail(g->image, "unexpected pixels", inside);
            pixels = *g->image->error ? 0 : grow(g, file + inside, count);
        }
        set32(base + out + 4 * i, record);
        set32(base + record, record + 8);
        set32(base + record + 8, pixels);
        memcpy(base + record + 12, frame + 12, 8);
    }
    set32(base + out + 4 * frames, get32(file + list + 4 * frames));
    set32(base + out + 4 * frames + 4, out);
    free(package);
    return out;
}

/* The same for one that is drawn here. */
static uint32_t grow_drawn(Growing *g, Drawn drawn)
{
    const uint32_t frames = drawn_frames(drawn);
    const uint32_t out = grow(g, NULL, 4 * frames + 8), records = grow(g, NULL, 0x14 * frames);
    uint8_t *base = g->image->data + g->start;
    for (uint32_t i = 0; i < frames && !*g->image->error; ++i) {
        /* The game reads rows of whole words. */
        enum { ROW = (DRAWN_SIDE + 3) & ~3 };
        uint8_t pixels[DRAWN_SIDE * DRAWN_SIDE], rows[ROW * DRAWN_SIDE] = {0};
        drawn_picture(drawn, i, pixels);
        for (int y = 0; y < DRAWN_SIDE; ++y) memcpy(rows + y * ROW, pixels + y * DRAWN_SIDE, DRAWN_SIDE);
        const uint32_t at = grow_pixels(g, rows, sizeof rows), record = records + 0x14 * i;
        set32(base + out + 4 * i, record);
        set32(base + record, record + 8);
        set32(base + record + 8, at);
        set32(base + record + 12, DRAWN_SIDE << 16 | DRAWN_SIDE);
        set32(base + record + 16, DRAWN_SIDE / 2 << 16 | (DRAWN_SIDE - 3));
    }
    if (*g->image->error) return 0;
    set32(base + out + 4 * frames, 1); /* and from the start again */
    set32(base + out + 4 * frames + 4, out);
    return out;
}

/* What a pickup looks like: a reward's own picture, or one of the drawn ones
 * behind them. A trap looks like something that everybody wants. */
enum { LOOK_DRAWN = REWARDS, LOOKS = LOOK_DRAWN + DRAWN_COUNT };

static int look_of(Reward reward)
{
    const int code = reward;
    if (code < REWARDS) return code;
    if (code < STAGE_ITEM) return POWER;
    if (code < TRAP_ITEM) return LOOK_DRAWN + DRAWN_WAY;
    if (code < FOREIGN) return EXTRA_LIFE;
    return LOOK_DRAWN + (code == FOREIGN_KEY ? DRAWN_KEY : DRAWN_OTHER);
}

static const char *look_key(int look)
{
    static const char *const drawn[DRAWN_COUNT] = {"~key", "~other", "~way"};
    return look < REWARDS ? reward_info[look].key : drawn[look - LOOK_DRAWN];
}

static int by_key(const void *a, const void *b)
{
    return strcmp(look_key(*(const int *)a), look_key(*(const int *)b));
}

enum { PLAIN_TEMPLE = 1 };  /* a picture number of Temple that the stock file leaves empty */

static uint32_t palette_of(const uint8_t *rom, int look)
{
    if (look >= LOOK_DRAWN) return 0x80000000u | (DRAWN_PALETTES + DRAWN_PALETTE_SIZE * (uint32_t)(look - LOOK_DRAWN));
    const RewardInfo *info = &reward_info[look];
    if (look == POWER) return 0x800b1e68; /* the game's own ice blue, on Herbs */
    return get32(rom + places[world_stage(info->donor_stage)->first + info->donor_index].record + 0x28);
}

static uint32_t jump_and_link(uint32_t target)
{
    return 0x0c000000 | (target >> 2 & 0x3ffffff);
}

/* The elevator's own actor shows the reward in place of the map and asks the
 * Randomizer to give it. The rest of its script stays. */
static void temple_check(Image *image, uint32_t palette)
{
    const uint32_t low = palette + 4;
    image_expect(image, 0xcc368, 0x3c02802f, 0x3c040000 | ((low + 0x8000) >> 16)); /* lui a0 */
    image_expect(image, 0xcc36c, 0x8c4282b8, 0x24840000 | (low & 0xffff));         /* addiu a0,a0 */
    image_expect(image, 0xcc378, 0x0c007207, jump_and_link(0x8001c528));           /* palette_acquire */
    image_expect(image, 0xcc37c, 0x00442021, NOP);
    image_expect(image, 0xcc384, 0x24050024, 0x24050020);                          /* 32 lines */
    image_expect(image, 0xcc3a8, 0x02002021, 0x26040000 | 4 * PLAIN_TEMPLE);       /* addiu a0,s0 */
    image_expect(image, 0xcc428, 0x8e100000, 0x8e100000 | 4 * PLAIN_TEMPLE);       /* lw s0 */
    image_expect(image, 0xcc53c, 0x0c01d512, jump_and_link(TEMPLE_AWARD_PC));
}

/* The original pickup manager expects every selector in the active stage.
 * Keep the stock file and append self-contained frames from each donor. */
void image_training(Image *image, const uint8_t *rom, uint32_t pictures[REWARDS])
{
    const uint32_t row = FILES + 12 * world_stages[0].resources;
    const uint32_t from = image_word(image, row), stock = image_word(image, row + 4) - from;
    Growing g = {image, IMAGE_FILES, 0};
    grow(&g, rom + from, stock);
    const uint32_t table = grow(&g, NULL, 4 * REWARDS);
    for (unsigned i = 0; i < REWARDS && !*image->error; ++i) {
        if (i == POWER) continue; /* a Randomizer reward only */
        uint32_t frame = grow_picture(&g, rom, (Reward)i);
        image_put(image, g.start + table + i * 4, frame);
        pictures[i] = table / 4 + i;
    }
    grow(&g, NULL, 0);
    image_put(image, row, g.start);
    image_put(image, row + 4, g.start + g.size);
}

static void place_pickups(Image *image, const uint8_t *rom, const Plan *plan)
{
    for (unsigned s = 0; s < WORLD_STAGES; ++s) {
        const WorldStage *stage = &world_stages[s];
        /* One picture for each kind of reward, in the reference's order. */
        int kinds[PICKUPS + 1];
        unsigned count = 0;
        for (unsigned i = 0; i <= stage->count; ++i) {
            if (i == stage->count && stage->number) break;
            const int look = look_of(plan->at[i < stage->count ? stage->first + i : TEMPLE_CHECK]);
            unsigned k = 0;
            while (k < count && kinds[k] != look) ++k;
            if (k == count) kinds[count++] = look;
        }
        qsort(kinds, count, sizeof *kinds, by_key);

        const uint32_t row = FILES + 12 * stage->resources;
        Growing g = {image, IMAGE_FILES + SLOT * s, 0};
        const uint32_t from = image_word(image, row), stock = image_word(image, row + 4) - from;
        if (image_word(image, row + 8)) image_fail(image, "unexpected file", stage->resources);
        if (*image->error) return;
        grow(&g, rom + from, stock);
        const uint32_t table = grow(&g, NULL, 4 * count);
        uint32_t numbers[LOOKS] = {0};
        for (unsigned k = 0; k < count && !*image->error; ++k) {
            const uint32_t picture = kinds[k] < REWARDS ? grow_picture(&g, rom, (Reward)kinds[k]) : grow_drawn(&g, (Drawn)(kinds[k] - LOOK_DRAWN));
            image_put(image, g.start + table + 4 * k, picture);
            numbers[kinds[k]] = table / 4 + k;
        }
        grow(&g, NULL, 0);
        image_put(image, row, g.start);
        image_put(image, row + 4, g.start + g.size);

        for (unsigned i = 0; i < stage->count; ++i) {
            const int look = look_of(plan->at[stage->first + i]);
            /* A drawn one lies there like Herbs. */
            const RewardInfo *info = &reward_info[look < REWARDS ? look : HERBS];
            const uint8_t *donor = rom + places[world_stage(info->donor_stage)->first + info->donor_index].record;
            const uint32_t record = places[stage->first + i].record;
            image_put(image, record + 0x10, get32(donor + 0x10));                          /* kind */
            image_put(image, record + 0x14, (get32(rom + record + 0x14) & 0x8000) | (stage->first + i));
            image_put(image, record + 0x18, 0x80000000u | AWARD_PC);
            image_put(image, record + 0x1c, get32(donor + 0x1c));                          /* width */
            image_put(image, record + 0x20, get32(donor + 0x20));                          /* height */
            image_put(image, record + 0x24, numbers[look]);
            image_put(image, record + 0x28, palette_of(rom, look));
        }
        if (!stage->number) {
            const int look = look_of(plan->at[TEMPLE_CHECK]);
            image_expect(image, g.start + 4 * PLAIN_TEMPLE, 0, image_word(image, g.start + 4 * numbers[look]));
            temple_check(image, palette_of(rom, look));
        }
    }
}

/* ---- Powers and experience ---------------------------------------------- */

/* Each power's place is in instructions `slti v0,v0,tier`. The first one is
 * tested as `bgtz v0`, which has no room for a number, so its test begins with
 * `slti t0,v0,tier`. */
static const struct {
    uint32_t at;
    uint8_t power;
} gates[POWER_WORDS] = {{0x3d62c, 1}, {0x4b084, 2}, {0x4b0f4, 2}, {0x4afbc, 3}, {0x4aea8, 4}, {0x515a0, 5},
                        {0x535c4, 5}, {0x3d728, 6}, {0x5b5dc, 7}, {0x4b2b4, 8}, {0x4b018, 0}};
enum { SLTI = 0x28420000, SLTI_FIRST = 0x28480000, ICONS = POWER_ICONS, HELP = POWER_HELP, BLAST = 0x4b018 };

void image_power_words(const uint8_t *order, PowerWord *words)
{
    unsigned tier[POWERS];
    for (unsigned i = 0; i < POWERS; ++i) tier[order[i]] = i + 1;
    for (unsigned i = 0; i < POWER_WORDS; ++i)
        words[i] = (PowerWord){gates[i].at, (gates[i].power ? SLTI : SLTI_FIRST) | tier[gates[i].power]};
}

static void order_powers(Image *image, const uint8_t *order)
{
    unsigned tier[POWERS];
    uint32_t icons[POWERS], help[POWERS];
    for (unsigned i = 0; i < POWERS; ++i) {
        tier[order[i]] = i + 1;
        icons[i] = image_word(image, ICONS + 4 * i);
        help[i] = image_word(image, HELP + 4 * i);
    }
    for (unsigned i = 0; i < POWER_WORDS - 1; ++i)
        image_expect(image, gates[i].at, SLTI | (gates[i].power + 1u), SLTI | tier[gates[i].power]);
    const uint32_t old[] = {0x1c400002, 0x34028000, 0x24024000, 0x8fbf0010, 0x27bd0018, 0x03e00008, NOP};
    const uint32_t now[] = {0x28480000 | tier[0], /* slti  t0,v0,tier */
                            0x00084380,           /* sll   t0,t0,14 */
                            0x34028000,           /* ori   v0,zero,0x8000 */
                            0x00481023,           /* subu  v0,v0,t0 */
                            0x8fbf0010, 0x03e00008, 0x27bd0018};
    for (unsigned i = 0; i < 7; ++i) image_expect(image, BLAST + 4 * i, old[i], now[i]);
    for (unsigned i = 0; i < POWERS; ++i) {
        image_put(image, ICONS + 4 * i, icons[order[i]]);
        image_put(image, HELP + 4 * i, help[order[i]]);
    }
}

void image_open_levels(Image *image)
{
    for (unsigned i = 0; i < WORLD_STAGES; ++i) {
        const uint32_t at = 0xa6ffc + 2u * (unsigned)world_stages[i].number;
        image->data[at] = 20000 >> 8;
        image->data[at + 1] = 20000 & 255;
    }
}

static void experience(Image *image, bool pickups)
{
    image_open_levels(image);
    if (!pickups) return;
    /* Fights give none, and the combo display doesn't promise any. */
    image_expect(image, 0x2eda8, 0xac24200c, NOP);
    image_expect(image, 0x54ce8, 0xac23200c, NOP);
    image_expect(image, 0x57d60, 0xac23200c, NOP);
    image_expect(image, 0x57e2c, 0xac23200c, NOP);
    image_expect(image, 0x63704, 0x0c01cf9d, NOP);
    image_expect(image, 0x63724, 0x0c01cf9d, NOP);
}

/* ---- Enemies ------------------------------------------------------------ */

typedef struct {
    uint32_t at, old, now;
} Edit;

static void edit(Image *image, const Edit *list, unsigned count)
{
    for (unsigned i = 0; i < count; ++i) image_expect(image, list[i].at, list[i].old, list[i].now);
}

/* Water loads two files for its enemies. Each load is a file's number, twice,
 * and the address that the type table reads (lui and sw). */
static void water_enemies(Image *image, WaterEnemies kind)
{
    static const struct {
        uint16_t first, first_high, first_low, second, second_high, second_low;
    } files[] = {[WATER_HULK] = {0x25, 0x801b, 0xe578, 0, 0, 0},
                 [WATER_FAST] = {0x20, 0x800c, 0x2560, 0x8d, 0x802e, 0x7268},
                 [WATER_15] = {0x8e, 0x8011, 0x1528, 0x8f, 0x8011, 0x2008},
                 [WATER_16] = {0x8e, 0x8011, 0x1528, 0x90, 0x802c, 0x0fa0},
                 [WATER_17] = {0x8e, 0x8011, 0x1528, 0x91, 0x8011, 0x1ed0},
                 [WATER_14_16] = {0x8e, 0x8011, 0x1528, 0x90, 0x802c, 0x0fa0}};
    if (kind == WATER_STOCK) return;
    const Edit first[] = {{0xb58b8, 0x2404008c, 0x24040000u | files[kind].first},
                          {0xb58c8, 0x3c018011, 0x3c010000u | files[kind].first_high},
                          {0xb58cc, 0xac2514c0, 0xac250000u | files[kind].first_low},
                          {0xb58d4, 0x2404008c, 0x24040000u | files[kind].first}};
    edit(image, first, 4);
    if (kind == WATER_HULK) {
        /* One large file. The second load goes. */
        static const uint32_t second[] = {0x0c019738, 0x2404008d, 0x0c01990f, 0x00402021, 0x00402821,
                                          0x3c01802e, 0xac257268, 0x0c019759, 0x2404008d};
        for (unsigned i = 0; i < 9; ++i) image_expect(image, 0xb58d8 + 4 * i, second[i], NOP);
        return;
    }
    const Edit second[] = {{0xb58dc, 0x2404008d, 0x24040000u | files[kind].second},
                           {0xb58ec, 0x3c01802e, 0x3c010000u | files[kind].second_high},
                           {0xb58f0, 0xac257268, 0xac250000u | files[kind].second_low},
                           {0xb58f8, 0x2404008d, 0x24040000u | files[kind].second}};
    edit(image, second, 4);
    if (kind == WATER_15 || kind == WATER_16 || kind == WATER_14_16) {
        image_compact(image, files[kind].first);
        image_compact(image, files[kind].second);
    }
}

static void place_enemies(Image *image, const Plan *plan)
{
    for (unsigned i = 0; i < ENEMY_RECORDS; ++i)
        image_expect(image, enemy_records[i].record, enemy_records[i].stock, plan->enemy[i]);
    water_enemies(image, plan->water);
    if (plan->fast_prison) {
        /* At the start and once more on the way: file 20 in place of 8E. */
        static const Edit prison[] = {
            {0x1123c, 0x2404008e, 0x24040020}, {0x1124c, 0x3c018011, 0x3c01800c},
            {0x11250, 0xac251528, 0xac252560}, {0x11258, 0x2404008e, 0x24040020},
            {0xc4e20, 0x2404008e, 0x24040020}, {0xc4e30, 0x3c018011, 0x3c01800c},
            {0xc4e34, 0xac251528, 0xac252560}, {0xc4e3c, 0x2404008e, 0x24040020}};
        edit(image, prison, sizeof prison / sizeof *prison);
    }
}

void image_plan(Image *image, const PlanOptions *options, const Plan *plan)
{
    uint8_t *clean = malloc(ROM_SIZE);
    if (!clean) {
        image_fail(image, "no memory", ROM_SIZE);
        return;
    }
    memcpy(clean, image->data, ROM_SIZE);
    place_pickups(image, clean, plan);
    free(clean);
    experience(image, options->powers);
    /* Powers that come one by one open during play (run.c). Until then none
     * may have its stock place: code that differs from the clean image is
     * interpreted, and only then does it see what is written there. */
    static const uint8_t apart[POWERS] = {8, 0, 1, 2, 3, 4, 5, 6, 7};
    if (plan->single) order_powers(image, apart);
    else if (options->shuffle_powers || plan->network) order_powers(image, plan->order);
    if (plan->required_powers >= 0) image_expect(image, 0xc299c, 0x286313ec, 0x28630000 | (uint32_t)plan->required_xp);
    /* Water's scripted way to its last part adds one to the checkpoint. It has
     * to be 6 even if a key was found elsewhere and a checkpoint was skipped. */
    image_expect(image, 0xb9330, 0x24420001, 0x24020006);
    if (options->enemies) place_enemies(image, plan);
}
