/* Campaign from the stock stage loader. See Sigma VI's
 * stage_lab.py for the service boundary and the attribution of addresses. */
#include "context.h"
#include "temple.h"
#include <stdlib.h>

typedef struct {
    Word id, start, end, packed;
} File;
typedef struct {
    unsigned end;
    uint16_t pad;
} Run;
#include "index.inc"
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

static Word transfer(Stage *s, Word id, Word destination)
{
    for (unsigned i = 0; i < COUNT(files); ++i) {
        const File *f = &files[i];
        if (id != f->id) continue;
        Word length = f->end - f->start;
        Word bytes = f->packed ? big32(s->rom + f->start) : length;
        if (destination) {
            uint8_t *target = span(s, destination, bytes);
            if (s->lift.journal_on) lift_journal(s, destination, bytes);
            s->file_address[id] = destination;
            if (destination == 0x802ece30u) s->overlay = id;
            if (f->packed)
                temple_unpack(s->rom, f->start, length, target);
            else
                memcpy(target, s->rom + f->start, bytes);
        }
        return bytes;
    }
    fail(s, "file", id);
    return 0;
}

/* Hooks outside the running scheduler. In particular do not suppress the
 * stock arena, palette management or per-actor texture slot lifetime. */
static void install(Stage *s)
{
    /* Gate off pad_cancel_pulses and pad_probe_accessory at menu entry.
     * The host supplies file operations below the original save wrappers. */
    const Word hooks[] = {FRAME,  0x142cc, SPIN,    0x28610, 0x65d64, 0x65ce0, 0x707b4, 0x8e910, 0x1b928,
                          0xa48,  0x1b53c, 0x64930, 0x7077c, 0x70784, 0x707c4, 0x707dc, 0x8d4,   0x8dc,
                          0x19c8, 0x19f0,  0x1ec20, 0xe000,  0x8ea30, 0x8e980, 0x1f0c,  0x3c5cc, 0x728b0};
    for (unsigned i = 0; i < COUNT(hooks); ++i)
        s->hooks[hooks[i] / 4] = 1;
    /* IV's differential retains its original renderer boundary. Campaign
     * runs the producers, texture groups, decompression and upload drain.
     * This includes gameplay processes launched by texture groups. */
    if (s->mode != TEMPLE_REGRESSION) s->hooks[TITLE / 4] = 1;
    if (s->mode == CAMPAIGN_LIVE) {
        const Word storage[] = {0x3c2a0, 0x1890, 0x1934, 0x1d08, 0x1ed8, 0x78a18};
        for (unsigned i = 0; i < COUNT(storage); ++i)
            s->hooks[storage[i] / 4] = 1;
    }
    if (s->mode == TEMPLE_REGRESSION) {
        const Word legacy[] = {0x1ca68, 0x1b57c, 0x322c,  0x1d1bc, 0x1d7f0, 0x1d6ec, 0x1dc00, 0x1a8e0,
                               0x1aae8, 0x24f74, 0x1eae4, 0x1ebb8, 0x1ca88, 0x1d520, 0x1d474, 0x1d3f0,
                               0x19c24, 0x19114, 0x1a60c, 0x2dc8,  0x2da8,  0x615d8};
        for (unsigned i = 0; i < COUNT(legacy); ++i)
            s->hooks[legacy[i] / 4] = 1;
    }
    /* The Sigma tapes start panel fades with the lab brightness state. */
    if (s->mode == CAMPAIGN_REFERENCE) s->hooks[0x615d8 / 4] = 1;
    if (s->mode != CAMPAIGN_LIVE) memset(s->hooks + 0x649f8 / 4, BOUNDARY_HOOK, (0x65388 - 0x649f8) / 4);
    memset(s->hooks + 0x7dce0 / 4, BOUNDARY_HOOK, (0x88cb8 - 0x7dce0) / 4);
    /* Processes on host stacks. AURORA_THREADS=off interprets the original
     * switches, which keeps every function that can wait interpreted too. */
    const char *threads = getenv("AURORA_THREADS");
    s->threads = context_available() && !(threads && !strcmp(threads, "off"));
    const Word switches[] = {CONTEXT_SAVE, CONTEXT_RESUME, CONTEXT_SWITCH, CONTEXT_RESTART};
    for (unsigned i = 0; s->threads && i < COUNT(switches); ++i)
        s->hooks[switches[i] / 4] = 1;
}

static bool host_service(Stage *s, Word pc)
{
    Word *r = s->cpu.r, value = 0;
    unsigned hook = s->hooks[(pc - 0x80000000u) / 4];
    if (hook == OBSERVE_HOOK) return false;
    if (hook >= 2 && hook < BOUNDARY_HOOK) return project_call(s, hook - 2);
    if (pc >= 0x800649f8 && s->sink && (pc < 0x80065388 || (pc >= 0x8007dce0 && pc < 0x80088cb8))) {
        if (!sound_service(s, pc, &value)) return false;
        r[2] = value;
        return true;
    }
    switch (pc) {
    case 0x80000000u + CONTEXT_SAVE:
        context_save(s, r[4]);
        return true;
    case 0x80000000u + CONTEXT_SWITCH:
        if (s->lift.shadow) lift_abandon(s);
        context_switch(s, r[4], r[5]);
        return true;
    case 0x80000000u + CONTEXT_RESUME:
        if (s->lift.shadow) lift_abandon(s);
        context_resume(s, r[4]);
        break;
    case 0x80000000u + CONTEXT_RESTART:
        if (s->lift.shadow) lift_abandon(s);
        context_restart(s, r[4]);
        break;
    case 0x80078a18:
        /* Start the original restore job with the selected record. */
        r[4] = s->restore_slot;
        return false;
    case 0x8003c2a0:
        value = !s->save || s->save->blocked;
        break;
    case 0x80001890:
    case 0x80001934:
        if (!s->save || s->save->blocked)
            value = 2;
        else if (pc == 0x80001890 && !s->save->present)
            value = 5;
        else
            put32(s, word_at(s, r[29] + 20), 0);
        break;
    case 0x80001d08:
        if (!s->save || !s->save->present)
            value = 5;
        else {
            if (s->lift.journal_on) lift_journal(s, r[6], SAVE_SIZE);
            memcpy(span(s, r[6], SAVE_SIZE), s->save->bytes, SAVE_SIZE);
        }
        break;
    case 0x80001ed8: {
        CampaignSave *save = s->save;
        const uint8_t *bytes = span(s, r[6], SAVE_SIZE);
        if (!save || save->blocked || !save->commit)
            value = 2;
        else if (!s->lift.mute) {
            if (!save->commit(save->context, bytes))
                value = 2;
            else {
                memcpy(save->bytes, bytes, SAVE_SIZE);
                save->present = true;
            }
        }
        break;
    }
    case 0x800728b0:
        /* Observe the arguments to draw_inventory_panel. The selection,
         * item dispatch and consumption still belong to the menu job. */
        s->state.inventory = true;
        s->state.item_slot = (Signed)r[4];
        s->state.power_index = (Signed)r[5];
        s->state.power_page = (Signed)r[6];
        return false;
    case 0x80012f70:
    case 0x800142cc:
        s->armed = true;
        return false;
    case 0x80014280:
        return false;
    case 0x80028610:
        if (s->live) return false;
        break;
    case 0x80065d64:
        transfer(s, r[4], r[5]);
        value = 1;
        break;
    case 0x80065ce0:
        value = (transfer(s, r[4], 0) + 15) & ~15u;
        break;
    case 0x8000322c:
        value = r[4];
        break; /* retain the pose, decode on presentation */
    case 0x800707b4:
        value = s->pad;
        break;
    case 0x8008e910:
        value = 0x1234;
        break;
    }
    r[2] = value;
    return true;
}

/* A service that declines leaves the call to recovered C, if any is bound. */
bool service(Stage *s, Word pc)
{
    unsigned hook = s->hooks[(pc - 0x80000000u) / 4];
    bool again = s->lift.asked;
    s->lift.asked = false;
    if ((hook != LIFT_HOOK && host_service(s, pc)) || lift_service(s, pc)) return true;
    if (hook >= OBSERVE_HOOK && s->lift.observe && !again) s->lift.observe(s->lift.incoming_context, s, pc);
    return false;
}

static Word call(Stage *s, Word entry, bool args, Word first, Word second)
{
    Registers saved = s->cpu;
    s->cpu.r[29] = entry == 0x80015950 ? 0x807e0000 : 0x807d0000;
    s->cpu.r[31] = 0x80000000u + RETURN_PC;
    if (args) {
        s->cpu.r[4] = first;
        s->cpu.r[5] = second;
    }
    if (execute(s, entry) != RETURN_PC) fail(s, "call", entry);
    Word result = s->cpu.r[2];
    s->cpu = saved;
    return result;
}

static FighterState fighter(Stage *s, Word c, Word a)
{
    return (FighterState){(int)half_at(s, c + 0x6d8),        (int)half_at(s, a + 0x78),
                          (Signed)word_at(s, a + 0x2c) >> 8, (Signed)word_at(s, a + 0x30) >> 8,
                          (int16_t)half_at(s, c + 0x654),    (int)half_at(s, c + 0x6aa)};
}

/* Bounded copies of item names and the current description. Keep addresses,
 * strings, and the user's image local. A list entry of 1 requests extra space. */
static void caption(Stage *s, Word source, char *dst, unsigned limit)
{
    for (unsigned i = 0; i < limit; i++) {
        Word ch = byte_at(s, source + i);
        if (ch < 32 || ch > 126 || i + 1 == limit) {
            dst[i] = 0;
            return;
        }
        dst[i] = (char)ch;
    }
}

static void inventory(Stage *s, StageState *v)
{
    Word list = 0;
    memset(v->items, 0, sizeof(v->items));
    memset(v->description, 0, sizeof(v->description));
    for (int i = 0; i < 10; i++) {
        Word item = word_at(s, 0x800a600c + 4 * i);
        if (item > 46) continue;
        caption(s, word_at(s, 0x800a633c + 4 * item), v->items[i], sizeof(v->items[i]));
        if (i == v->item_slot) list = word_at(s, 0x800a6a74 + 4 * item);
    }
    if (v->power_page && (unsigned)v->power_index < 9) list = word_at(s, 0x800a6ca0 + 4 * v->power_index);
    for (unsigned i = 0; list && i < 12; i++) {
        Word line = word_at(s, list + 4 * i);
        if (!line) break;
        if (line != 1) caption(s, line, v->description[i], sizeof(v->description[i]));
    }
}

static void sample(Stage *s)
{
    StageState *snp = &s->state;
    snp->selector = (int)half_at(s, 0x802c18f8);
    snp->lock = (Signed)word_at(s, 0x800eec1c);
    snp->gates = (int)half_at(s, 0x802c1140);
    snp->finish = (int)half_at(s, 0x800c11b2);
    snp->lives = (Signed)word_at(s, 0x8010bcfc);
    snp->xp = (Signed)word_at(s, 0x8011200c);
    snp->stage = (Signed)word_at(s, 0x8009a910);
    Word c = word_at(s, 0x802c1ac0), a = word_at(s, 0x802e73dc);
    snp->player = (FighterState){0};
    if (c && a) snp->player = fighter(s, c, a);
    snp->mana = c ? (int)half_at(s, c + 0x656) : 0;
    if (snp->inventory) inventory(s, snp);
    snp->overlay = s->overlay;
    snp->awards = word_at(s, 0x802c0d54);
    for (unsigned i = 0; i < 10; ++i)
        snp->slots[i] = (Signed)word_at(s, 0x800a600c + i * 4);
    Word objects = word_at(s, 0x80111ff8);
    for (int i = 0; i < 4; i++)
        snp->columns[i] = !snp->stage && c && a ? (Signed)word_at(s, objects + (0x137 + i) * 0x48 + 0x30) : 0;
    snp->enemy_count = 0;
    unsigned seen = 0;
    for (Word node = word_at(s, 0x80111eac); node; node = word_at(s, node)) {
        if (++seen > 256) fail(s, "controller chain", node);
        Word slot = half_at(s, node + 0x6d8);
        if (slot < 2 || slot > 5) continue;
        if (snp->enemy_count >= MAX_ENEMIES) fail(s, "fighter slots", node);
        snp->enemies[snp->enemy_count++] = fighter(s, node, word_at(s, node + 0x6e0));
    }
}

static void resume_latest(Stage *s)
{
    /* SaveFields and SaveRecord in src/n64/include/save_buffer.h. The
     * original read wrapper validates the checksum and the original
     * restore routine installs options, lives, XP, inventory and loader. */
    const Word buffer = 0x800b9be0;
    if (!s->save || !s->save->present || s->save->blocked || call(s, 0x8003c2e8, true, buffer, 0))
        fail(s, "cannot read campaign save", 0);
    Word newest = 0, found = 0;
    for (Word i = 0; i < 14; i++) {
        if (word_at(s, buffer + 4 + 4 * i)) continue;
        Word record = buffer + 0x5c + 0x7c * i;
        Word stage = word_at(s, record + 4), seq = word_at(s, record);
        if ((!stage || (stage > 5 && stage != 8 && stage != 9)) || word_at(s, record + 0x58) > 4)
            fail(s, "invalid saved stage or difficulty", i);
        for (Word j = 0; j < 10; j++) {
            Word item = word_at(s, record + 0x10 + j * 4);
            if (item != UINT32_MAX && item > 46) fail(s, "invalid saved inventory", i);
        }
        if (!found || seq > newest) {
            s->restore_slot = i;
            newest = seq;
            found = 1;
        }
    }
    if (!found) fail(s, "no occupied save slots", 0);
    call(s, 0x8002830c, true, 0x15, 0x80078a18);
}

/* Run the frame loop up to the next point where the host acts. */
static Word advance(Stage *s, Word at)
{
    return s->loop ? context_continue(s) - 0x80000000u : execute(s, 0x80000000u + at);
}

static void start(Stage *s, unsigned number, unsigned retry, unsigned difficulty, bool resume)
{
    if (setjmp(s->trap)) return;
    s->budget = 60000000;
    memcpy(s->ram + 0x400, s->rom + 0x1000, 0xb4fc0 - 0x1000);
    if (!number) transfer(s, 0xa0, 0x802ece30);
    install(s);
    bind_projections(s);
    s->armed = true;
    s->cpu.r[29] = 0x807c0000;
    s->cpu.r[31] = 0x80000000u + RETURN_PC;
    s->loop = s->threads && lift_bound(s, 0x80012e04);
    Word at = s->loop ? context_run(s, 0x80012e04) - 0x80000000u : execute(s, 0x80012e04);
    if (at != FRAME) fail(s, "frame loop", s->pc);
    s->live = true;
    call(s, 0x80028280, false, 0, 0);
    call(s, 0x80024520, false, 0, 0);
    call(s, 0x80015e44, true, 17, 31);
    call(s, 0x8007ad4c, false, 0, 0);
    if (s->mode != TEMPLE_REGRESSION) {
        /* Direct entry bypasses title setup. The first loading panel uses
         * the shared font before the stage loader installs its own copy.
         * Use temporary host expansion RAM and complete the transfer here. */
        put32(s, 0x802c16c0, UINT32_MAX);
        call(s, 0x8001c98c, false, 0, 0);
        transfer(s, 0x5d, 0x80500000);
        call(s, 0x80002dc8, true, 0x80500000, 0);
        call(s, 0x8001d7f0, true, 0, 0);
    }
    put16(s, 0x802c18f8, retry);
    put16(s, 0x802ece18, 2);
    put16(s, 0x802ece2a, 4);
    put16(s, 0x802c1a04, 1);
    put16(s, 0x8009aff6, 0);
    put16(s, 0x800a5fa8, difficulty);
    put16(s, 0x802e7dc8, difficulty);
    put32(s, 0x802e72c8, 0);
    put32(s, 0x8009a910, number);
    if (number) {
        /* Practice starts use experience at the recorded handoff. For
         * unplayed stages retain the last observed value (Prison). */
        static const unsigned xp[] = {0, 199, 631, 318, 1589, 1054, 0, 0, 1589, 1589};
        put32(s, 0x8011200c, xp[number]);
        put8(s, 0x80291c0c, 1);
    }
    put32(s, 0x8010bcfc, 2);
    if (resume)
        resume_latest(s);
    else
        call(s, 0x8002830c, true, 0x15, number ? 0x80016080 : 0x8000e0e0);
    sample(s);
}

/* A direct checkpoint is a placement like Sigma VI's entry test. First
 * let the normal loader populate the overlay and its retained storage.
 * A cold boss load would branch into absent Wind or Fortress code. */
static void place(Stage *s, unsigned retry)
{
    for (unsigned i = 0; i < 400 && (s->state.lock || s->state.player.action != 0x303); ++i)
        if (!stage_step(s, 0)) return;
    if (setjmp(s->trap)) return;
    if (s->state.lock || s->state.player.action != 0x303) fail(s, "checkpoint entry", retry);
    s->budget = 60000000;
    put16(s, 0x802c18f8, retry);
    put32(s, 0x802ece20, 0x80111eac);
    put32(s, 0x80111eac + 0x6f4, 0);
    call(s, 0x8002830c, true, 0x15, 0x80035f38);
    s->state.step = s->state.retraces = 0;
}

Stage *stage_open(const uint8_t *rom, size_t size, unsigned retry)
{
    return stage_start(rom, size, retry, 2);
}

Stage *stage_start(const uint8_t *rom, size_t size, unsigned retry, unsigned difficulty)
{
    return campaign_start(rom, size, 0, retry, difficulty, TEMPLE_REGRESSION);
}

static Stage *open_stage(const uint8_t *rom, size_t size, unsigned number, unsigned retry,
                         unsigned difficulty, StageMode mode, CampaignSave *save, bool resume)
{
    static const unsigned limits[] = {5, 9, 6, 8, 10, 5, 0, 0, 10, 9};
    if (number >= COUNT(limits) || !limits[number] || retry > limits[number] || difficulty > 4 ||
        !media_authentic(rom, size))
        return NULL;
    Stage *s = calloc(1, sizeof(*s));
    if (!s) return NULL;
    s->rom = rom;
    s->ram = calloc(1, RAM_SIZE);
    if (!s->ram) {
        free(s);
        return NULL;
    }
    s->mode = mode;
    s->save = save;
    start(s, number, mode == TEMPLE_REGRESSION ? retry : 0, difficulty, resume);
    if (retry && mode != TEMPLE_REGRESSION && !*s->error) place(s, retry);
    return s;
}

Stage *campaign_start(const uint8_t *rom, size_t size, unsigned number, unsigned retry, unsigned difficulty,
                      StageMode mode)
{
    return open_stage(rom, size, number, retry, difficulty, mode, NULL, false);
}

Stage *campaign_play(const uint8_t *rom, size_t size, unsigned number, unsigned retry, unsigned difficulty,
                     CampaignSave *save, bool resume)
{
    return open_stage(rom, size, number, retry, difficulty, CAMPAIGN_LIVE, save, resume);
}

void stage_close(Stage *s)
{
    if (s) {
        context_release(s);
        lift_release(s);
        free(s->ram);
        free(s);
    }
}
const StageState *stage_state(const Stage *s)
{
    return &s->state;
}
const char *stage_error(const Stage *s)
{
    return s ? s->error : "Cannot load clean USA Rev 0 ROM";
}

uint16_t stage_pad(unsigned step)
{
    return step < TAPE_LENGTH ? campaign_pad(step) : 0;
}

uint16_t campaign_pad(unsigned step)
{
    unsigned lo = 0, hi = COUNT(tape);
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2;
        if (step < tape[mid].end)
            hi = mid;
        else
            lo = mid + 1;
    }
    return lo < COUNT(tape) ? tape[lo].pad : 0;
}

bool stage_step(Stage *s, uint16_t p)
{
    if (!s || *s->error) return false;
    /* The front end owns the machine now. Nothing below it can run on. */
    if (s->state.ended) {
        ++s->state.step;
        return true;
    }
    s->leave = 0;
    if (setjmp(s->trap)) {
        /* The front end was requested from below a recovered C caller. */
        if (s->leave != TITLE) return false;
        s->state.ended = true;
        ++s->state.step;
        return true;
    }
    s->budget = 60000000;
    s->pad = (p & 0xff09) | ((p & 4) >> 1) | ((p & 2) << 1) | ((p & 0xe0) >> 1) | ((p & 16) << 3);
    s->armed = false;
    s->state.inventory = false;
    if (s->mode != TEMPLE_REGRESSION) {
        /* draw_begin_frame without its RSP command lists. */
        for (Word i = 0; i < 1024; ++i) {
            Word head = 0x802d0e40 + i * 0x58;
            put32(s, head, 0);
            put16(s, head + 0x4a, 0xffff);
        }
    }
    put32(s, 0x802c1bb8, 0x800c2950);
    put32(s, 0x802e8234, 0);
    put32(s, 0x802c16c0, UINT32_MAX);
    put32(s, 0x802c18f0, 0x80780000);
    Word at = advance(s, FRAME);
    for (int i = 0; at == SPIN; i++) {
        if (i >= 8) fail(s, "retrace stall", at);
        call(s, 0x80015950, false, 0, 0);
        ++s->state.retraces;
        at = advance(s, SPIN);
    }
    /* The original game-over and continue jobs own input until the
     * actual request to run the front end. A negative ID is also used
     * between stages and cannot identify this boundary. */
    if (at == TITLE) {
        s->state.ended = true;
        ++s->state.step;
        return true;
    }
    if (at != FRAME && at != 0x142cc) fail(s, "frame return", at);
    sample(s);
    ++s->state.step;
    return true;
}
