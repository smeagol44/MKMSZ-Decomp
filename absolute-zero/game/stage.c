/* Campaign from the stock stage loader. See Sigma VI's
 * stage_lab.py for the service boundary and the attribution of addresses. */
#include "cartridge.h"
#include "guest.h"
#include "temple.h"
#include <byward/context.h>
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
enum { STEP_BUDGET = 60000000 }; /* instructions before a step counts as stuck */
static const Word OVERLAY = 0x802ece30u;  /* where every overlay goes */
static const Word RESIDENT = 0x7ffff400u; /* resident addresses minus their place in the image */
/* The overlays that extensions may name: the campaign's stages. */
static const Word extension_banks[] = {0, 0x9b, 0x9c, 0x9d, 0x9e, 0x9f, TEMPLE_BANK, 0xa1, 0xa2};
enum { SHARED_HOOK = EXTENSION_HOOK + 15 }; /* several overlays have one there */

const Extension *stage_extension(const Machine *s)
{
    return ((const Stage *)(const void *)s)->extension;
}

void *stage_extra(Machine *s)
{
    return stage_of(s)->extra;
}

static void apply_patches(Machine *s, Word bank)
{
    const Extension *e = stage_of(s)->extension;
    for (unsigned i = 0; i < e->patch_count; ++i) {
        const ExtensionPatch *p = &e->patches[i];
        if (p->bank != bank) continue;
        if (word_at(s, p->address) != p->old) machine_fail(s, "patched code differs", p->address);
        put32(s, p->address, p->now);
    }
}

/* The image's own table of files (config/files.tsv). A fighter's image moves
 * some of them. */
static bool placed(const Stage *stage, Word id, Word *start, Word *end)
{
    const uint8_t *row = stage->rom + 0xa5010 + 12 * id;
    Word from = big32(row), to = big32(row + 4);
    if (from < 0x1000 || to <= from || to > stage->extension->image_size) return false;
    *start = from;
    *end = to;
    return true;
}

/* Hand an overlay or any other file to the extension once it is in memory. */
static void arrived(Machine *s, Word id, Word address, Word size)
{
    const Extension *e = stage_of(s)->extension;
    if (!e) return;
    if (address == OVERLAY) apply_patches(s, id);
    if (e->loaded) e->loaded(s, id, address, size);
}

static Word deliver(Machine *s, Word id, Word from, Word end, bool packed, Word destination)
{
    Stage *stage = stage_of(s);
    Word length = end - from;
    Word bytes = packed ? big32(stage->rom + from) : length;
    if (destination) {
        uint8_t *target = span_out(s, destination, bytes);
        stage->host.file_address[id] = destination;
        if (destination == OVERLAY) s->bank = id;
        if (packed)
            temple_unpack(stage->rom, from, length, target);
        else
            memcpy(target, stage->rom + from, bytes);
        arrived(s, id, destination, bytes);
    }
    return bytes;
}

static Word transfer(Machine *s, Word id, Word destination)
{
    const Stage *stage = stage_of(s);
    const bool own = stage->rom != stage->clean;
    for (unsigned i = 0; i < COUNT(files); ++i) {
        const File *f = &files[i];
        if (id != f->id) continue;
        Word from = f->start, end = f->end;
        if (own) placed(stage, id, &from, &end);
        return deliver(s, id, from, end, f->packed != 0, destination);
    }
    /* A file that the clean image doesn't have: a fighter's own code. */
    Word from, end;
    if (own && id < COUNT(stage->host.file_address) && placed(stage, id, &from, &end))
        return deliver(s, id, from, end, false, destination);
    machine_fail(s, "file", id);
    return 0;
}

/* Whether [start, end) of an overlay, or of resident code for bank 0, differs
 * from the clean image that recovered C stands for. */
static bool replaced(Machine *s, Word start, Word end, unsigned bank)
{
    const Stage *stage = stage_of(s);
    const Extension *e = stage->extension;
    if (!e) return false;
    for (unsigned i = 0; i < e->patch_count; ++i)
        if (e->patches[i].bank == bank && e->patches[i].address >= start && e->patches[i].address < end) return true;
    if (stage->rom == stage->clean) return false;
    if (!bank) return memcmp(stage->rom + (start - RESIDENT), stage->clean + (start - RESIDENT), end - start) != 0;
    for (unsigned i = 0; i < COUNT(files); ++i) {
        const File *f = &files[i];
        if (f->id != bank) continue;
        Word from = f->start, to = f->end;
        placed(stage, bank, &from, &to);
        return to - from < end - OVERLAY ||
               memcmp(stage->rom + from + (start - OVERLAY), stage->clean + f->start + (start - OVERLAY), end - start);
    }
    return true;
}

/* After the host's own hooks and before recovered C binds. */
static void extend(Machine *s)
{
    const Extension *e = stage_of(s)->extension;
    if (!e) return;
    /* The typed bridge stands for the original bodies, too. */
    for (unsigned i = 0; bridge_entry(i); ++i) {
        const Word at = bridge_entry(i);
        for (unsigned k = 0; k < lift_module.entries; ++k)
            if (lift_module.entry[k].start == at && replaced(s, at, lift_module.entry[k].end, lift_module.entry[k].bank))
                s->hooks[(at - 0x80000000u) / 4] = 0;
    }
    for (unsigned i = 0; i < e->hook_count; ++i) {
        const Word pc = e->hooks[i].pc;
        if ((pc & 3) || pc - 0x80000000u >= RAM_SIZE) machine_fail(s, "extension hook", pc);
        uint8_t *hook = &s->hooks[(pc - 0x80000000u) / 4];
        unsigned bank = 0;
        while (bank < COUNT(extension_banks) && extension_banks[bank] != e->hooks[i].bank) ++bank;
        if (bank == COUNT(extension_banks) || *hook == SERVICE_HOOK || *hook >= CONTEXT_HOOK)
            machine_fail(s, "extension hook", e->hooks[i].pc);
        const unsigned value = EXTENSION_HOOK + bank;
        *hook = (uint8_t)(*hook >= EXTENSION_HOOK && *hook != value ? (unsigned)SHARED_HOOK : value);
    }
}

static bool claims(unsigned hook, unsigned bank)
{
    if (hook < EXTENSION_HOOK) return bridge_claims(hook, bank);
    return hook == SHARED_HOOK || !bank || hook == EXTENSION_HOOK || extension_banks[hook - EXTENSION_HOOK] == bank;
}

static bool extension_service(Machine *s, Word pc)
{
    const Extension *e = stage_of(s)->extension;
    for (unsigned i = 0; i < e->hook_count; ++i)
        if (e->hooks[i].pc == pc && (!e->hooks[i].bank || e->hooks[i].bank == s->bank)) return e->service(s, pc);
    return false;
}

/* Hooks outside the running scheduler. In particular do not suppress the
 * stock arena, palette management or per-actor texture slot lifetime. */
static void install(Machine *s)
{
    const StageMode mode = stage_of(s)->mode;
    /* Gate off pad_cancel_pulses and pad_probe_accessory at menu entry.
     * The host supplies file operations below the original save wrappers. */
    const Word hooks[] = {FRAME,  FRAME_SKIPPED, SPIN,    0x28610, 0x65d64, 0x65ce0, 0x707b4, 0x8e910, 0x1b928,
                          0xa48,  0x1b53c, 0x64930, 0x7077c, 0x70784, 0x707c4, 0x707dc, 0x8d4,   0x8dc,
                          0x19c8, 0x19f0,  0x1ec20, 0x8ea30, 0x8e980, 0x1f0c,  0x3c5cc, 0x728b0};
    for (unsigned i = 0; i < COUNT(hooks); ++i)
        s->hooks[hooks[i] / 4] = SERVICE_HOOK;
    /* IV's differential retains its original renderer boundary. Campaign
     * runs the producers, texture groups, decompression and upload drain.
     * This includes gameplay processes launched by texture groups. */
    if (mode != TEMPLE_REGRESSION) s->hooks[TITLE / 4] = SERVICE_HOOK;
    if (mode == CAMPAIGN_LIVE) {
        const Word storage[] = {0x3c2a0, 0x1890, 0x1934, 0x1d08, 0x1ed8, 0x78a18, 0x1f8c};
        for (unsigned i = 0; i < COUNT(storage); ++i)
            s->hooks[storage[i] / 4] = SERVICE_HOOK;
    }
    /* The tapes were recorded without story pages and credits. */
    if (mode != CAMPAIGN_LIVE) s->hooks[0xe000 / 4] = SERVICE_HOOK;
    if (mode == TEMPLE_REGRESSION) {
        const Word legacy[] = {0x1ca68, 0x1b57c, 0x322c,  0x1d1bc, 0x1d7f0, 0x1d6ec, 0x1dc00, 0x1a8e0,
                               0x1aae8, 0x24f74, 0x1eae4, 0x1ebb8, 0x1ca88, 0x1d520, 0x1d474, 0x1d3f0,
                               0x19c24, 0x19114, 0x1a60c, 0x2dc8,  0x2da8,  0x615d8};
        for (unsigned i = 0; i < COUNT(legacy); ++i)
            s->hooks[legacy[i] / 4] = SERVICE_HOOK;
    }
    /* The Sigma tapes start panel fades with the lab brightness state. */
    if (mode == CAMPAIGN_REFERENCE) s->hooks[0x615d8 / 4] = SERVICE_HOOK;
    if (mode != CAMPAIGN_LIVE) memset(s->hooks + 0x649f8 / 4, BOUNDARY_HOOK, (0x65388 - 0x649f8) / 4);
    memset(s->hooks + 0x7dce0 / 4, BOUNDARY_HOOK, (0x88cb8 - 0x7dce0) / 4);
    context_install(s);
    bridge_bind(s);
    extend(s);
    /* Recovered C binds after every other hook, so none overlaps one. */
    lift_bind(s);
}

static MachineStop stops(Machine *s, Word pc)
{
    switch (pc - 0x80000000u) {
    case FRAME:
    case FRAME_SKIPPED:
        return stage_of(s)->host.armed ? MACHINE_STOP : MACHINE_RUN;
    case TITLE:
        return MACHINE_LEAVE;
    case SPIN:
        return half_at(s, 0x802ecd44) < 2 ? MACHINE_STOP : MACHINE_RUN;
    }
    return MACHINE_RUN;
}

static bool host_service(Machine *s, Word pc)
{
    Stage *stage = stage_of(s);
    Hosted *host = &stage->host;
    Word *r = s->cpu.r, value = 0;
    unsigned hook = s->hooks[(pc - 0x80000000u) / 4];
    if (hook >= EXTENSION_HOOK && hook < CONTEXT_HOOK) return extension_service(s, pc);
    if (hook >= BRIDGE_HOOK && hook < EXTENSION_HOOK) return bridge_call(s, hook - BRIDGE_HOOK);
    if (pc >= 0x800649f8 && (stage->sink || stage->mode == CAMPAIGN_LIVE) && (pc < 0x80065388 || (pc >= 0x8007dce0 && pc < 0x80088cb8))) {
        if (!sound_service(s, pc, &value)) return false;
        r[2] = value;
        return true;
    }
    switch (pc) {
    case 0x80078a18:
        /* Start the original restore job with the selected record. */
        r[4] = stage->restore_slot;
        return false;
    case 0x8003c2a0:
        value = !stage->save || stage->save->blocked;
        break;
    case 0x80001890:
    case 0x80001934:
        if (!stage->save || stage->save->blocked)
            value = 2;
        else if (pc == 0x80001890 && !stage->save->present)
            value = 5;
        else
            put32(s, word_at(s, r[29] + 20), 0);
        break;
    case 0x80001d08:
        if (!stage->save || !stage->save->present)
            value = 5;
        else {
            memcpy(span_out(s, r[6], SAVE_SIZE), stage->save->bytes, SAVE_SIZE);
        }
        break;
    case 0x80001ed8: {
        CampaignSave *save = stage->save;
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
    case 0x80001f8c: {
        /* pad_schedule_pulses, which does nothing without a pak. */
        const Word sp = r[29];
        const Rhythm rhythm = {(int16_t)r[4], (int16_t)r[5], (int16_t)r[6], (int16_t)r[7],
                               (uint16_t)word_at(s, sp + 16), (uint16_t)word_at(s, sp + 20),
                               (int16_t)word_at(s, sp + 24), (int16_t)word_at(s, sp + 28)};
        if (!s->lift.mute && !half_at(s, 0x8009aff6)) pulse_start(&stage->pulse, &rhythm);
        return true;
    }
    case 0x80001f0c:
        if (!s->lift.mute) stage->pulse.running = stage->pulse.on = false;
        break;
    case 0x800728b0:
        /* Observe the arguments to draw_inventory_panel. The selection,
         * item dispatch and consumption still belong to the menu job. */
        host->state.inventory = true;
        host->state.item_slot = (Signed)r[4];
        host->state.power_index = (Signed)r[5];
        host->state.power_page = (Signed)r[6];
        return false;
    case 0x80000000u + FRAME:
    case 0x80000000u + FRAME_SKIPPED:
        host->armed = true;
        return false;
    case 0x80000000u + SPIN:
        return false;
    case 0x80028610:
        if (host->live) return false;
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
        value = host->pad;
        break;
    case 0x8008e910:
        value = 0x1234;
        break;
    }
    r[2] = value;
    return true;
}

const MachineHost mkmsz_host = {
    .map = {.save = 0x7ca64,
            .resume = 0x7ca9c,
            .change = 0x7caf8,
            .restart = 0x7cb84,
            .threads = 0xeed80,
            .threads_end = 0x10bc20,
            .stack_size = 0x620,
            .host_stacks = 0x7a0000,
            .threads_aside = 0x500000,
            .host_aside = 0xe0000,
            .side_stack = 0x807b0000},
    .stops = stops,
    .service = host_service,
    .claims = claims,
    .replaced = replaced,
    .lifted = &lift_module,
};

static Word call(Machine *s, Word entry)
{
    return machine_call(s, entry, entry == 0x80015950 ? 0x807e0000 : 0x807d0000);
}

static Word call_with(Machine *s, Word entry, Word first, Word second)
{
    const Registers saved = s->cpu;
    s->cpu.r[4] = first;
    s->cpu.r[5] = second;
    const Word result = call(s, entry);
    s->cpu = saved;
    return result;
}

Word stage_call(Machine *s, Word entry, Word a0, Word a1, Word a2, Word a3)
{
    /* Below the caller's own frame and the home of its arguments. */
    const Registers saved = s->cpu;
    const Word back = s->pc;
    s->cpu.r[4] = a0;
    s->cpu.r[5] = a1;
    s->cpu.r[6] = a2;
    s->cpu.r[7] = a3;
    const Word result = machine_call(s, entry, (saved.r[29] - 64) & ~7u);
    s->cpu = saved;
    s->pc = back;
    return result;
}

Word stage_call_idle(Machine *s, Word entry, Word a0, Word a1)
{
    return call_with(s, entry, a0, a1);
}

static FighterState fighter(Machine *s, Word c, Word a)
{
    return (FighterState){(int)half_at(s, c + 0x6d8),        (int)half_at(s, a + 0x78),
                          (Signed)word_at(s, a + 0x2c) >> 8, (Signed)word_at(s, a + 0x30) >> 8,
                          (int16_t)half_at(s, c + 0x654),    (int)half_at(s, c + 0x6aa)};
}

/* Bounded copies of item names and the current description. Keep addresses,
 * strings, and the user's image local. A list entry of 1 requests extra space. */
static void caption(Machine *s, Word source, char *dst, unsigned limit)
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

static void inventory(Machine *s, StageState *v)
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

static void sample(Machine *s)
{
    StageState *snp = &stage_of(s)->host.state;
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
    snp->overlay = s->bank;
    snp->awards = word_at(s, 0x802c0d54);
    for (unsigned i = 0; i < 10; ++i)
        snp->slots[i] = (Signed)word_at(s, 0x800a600c + i * 4);
    Word objects = word_at(s, 0x80111ff8);
    for (int i = 0; i < 4; i++)
        snp->columns[i] = !snp->stage && c && a ? (Signed)word_at(s, objects + (0x137 + i) * 0x48 + 0x30) : 0;
    snp->enemy_count = 0;
    unsigned seen = 0;
    for (Word node = word_at(s, 0x80111eac); node; node = word_at(s, node)) {
        if (++seen > 256) machine_fail(s, "controller chain", node);
        Word slot = half_at(s, node + 0x6d8);
        if (slot < 2 || slot > 5) continue;
        if (snp->enemy_count >= MAX_ENEMIES) machine_fail(s, "fighter slots", node);
        snp->enemies[snp->enemy_count++] = fighter(s, node, word_at(s, node + 0x6e0));
    }
}

static void resume_latest(Machine *s)
{
    /* SaveFields and SaveRecord in src/n64/include/save_buffer.h. The
     * original read wrapper validates the checksum and the original
     * restore routine installs options, lives, XP, inventory and loader. */
    const Word buffer = 0x800b9be0;
    Stage *stage = stage_of(s);
    if (!stage->save || !stage->save->present || stage->save->blocked || call_with(s, 0x8003c2e8, buffer, 0))
        machine_fail(s, "cannot read campaign save", 0);
    Word newest = 0, found = 0;
    for (Word i = 0; i < 14; i++) {
        if (word_at(s, buffer + 4 + 4 * i)) continue;
        Word record = buffer + 0x5c + 0x7c * i;
        Word number = word_at(s, record + 4), seq = word_at(s, record);
        if ((!number || (number > 5 && number != 8 && number != 9)) || word_at(s, record + 0x58) > 4)
            machine_fail(s, "invalid saved stage or difficulty", i);
        for (Word j = 0; j < 10; j++) {
            Word item = word_at(s, record + 0x10 + j * 4);
            if (item != UINT32_MAX && item > 46) machine_fail(s, "invalid saved inventory", i);
        }
        if (!found || seq > newest) {
            stage->restore_slot = i;
            newest = seq;
            found = 1;
        }
    }
    if (!found) machine_fail(s, "no occupied save slots", 0);
    call_with(s, 0x8002830c, 0x15, 0x80078a18);
}

/* Run the frame loop up to the next point where the host acts. */
static Word advance(Machine *s, Word at)
{
    return stage_of(s)->loop ? context_continue(s) - 0x80000000u : execute(s, 0x80000000u + at);
}

/* The environment of an older build must not be ignored in silence. */
static void refuse_old_variables(Machine *s)
{
    static const char *old[] = {"AURORA_LIFT", "AURORA_LIFT_EXCLUDE", "AURORA_LIFT_VERIFY", "AURORA_LIFT_UNPROVEN",
                                "AURORA_THREADS"};
    for (unsigned i = 0; i < COUNT(old); ++i)
        if (getenv(old[i])) machine_fail(s, "the AURORA_ variables are now named BYWARD_", i);
}

static void start(Machine *s, unsigned number, unsigned retry, unsigned difficulty, bool resume)
{
    Stage *stage = stage_of(s);
    if (setjmp(s->trap)) return;
    s->budget = STEP_BUDGET;
    refuse_old_variables(s);
    memcpy(s->ram + 0x400, stage->rom + 0x1000, 0xb4fc0 - 0x1000);
    if (stage->extension) {
        apply_patches(s, 0);
        if (stage->extension->open) stage->extension->open(s);
    }
    if (!number) transfer(s, TEMPLE_BANK, OVERLAY);
    install(s);
    stage->host.armed = true;
    s->cpu.r[29] = 0x807c0000;
    s->cpu.r[31] = 0x80000000u + RETURN_PC;
    stage->loop = s->threads && lift_bound(s, 0x80012e04);
    Word at = stage->loop ? context_run(s, 0x80012e04) - 0x80000000u : execute(s, 0x80012e04);
    if (at != FRAME) machine_fail(s, "frame loop", s->pc);
    stage->host.live = true;
    call(s, 0x80028280);
    call(s, 0x80024520);
    call_with(s, 0x80015e44, 17, 31);
    call(s, 0x8007ad4c);
    if (stage->mode != TEMPLE_REGRESSION) {
        /* Direct entry bypasses title setup. The first loading panel uses
         * the shared font before the stage loader installs its own copy.
         * Use temporary host expansion RAM and complete the transfer here. */
        put32(s, 0x802c16c0, UINT32_MAX);
        call(s, 0x8001c98c);
        transfer(s, 0x5d, 0x80500000);
        call_with(s, 0x80002dc8, 0x80500000, 0);
        call_with(s, 0x8001d7f0, 0, 0);
    }
    /* arena_hard_reset, as before the title. The first story page is
     * loaded into the arena before any stage sets it up. */
    if (stage->mode == CAMPAIGN_LIVE) call(s, 0x800663e0);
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
        static const unsigned xp[] = {0, 199, 631, 318, 1589, 1054, 0, 0, 1589, 1589, 0, 1589};
        put32(s, 0x8011200c, xp[number]);
        put8(s, 0x80291c0c, 1);
    }
    put32(s, 0x8010bcfc, 2);
    if (resume)
        resume_latest(s);
    else
        call_with(s, 0x8002830c, 0x15, number ? 0x80016080 : 0x8000e0e0);
    if (stage->extension && stage->extension->started) stage->extension->started(s);
    sample(s);
}

/* A direct checkpoint is a placement like Sigma VI's entry test. First
 * let the normal loader populate the overlay and its retained storage.
 * A cold boss load would branch into absent Wind or Fortress code. */
static void place(Machine *s, unsigned retry)
{
    Stage *stage = stage_of(s);
    StageState *state = &stage->host.state;
    for (unsigned i = 0; i < 400 && (state->lock || state->player.action != 0x303); i += !stage_reading(stage))
        if (!stage_step(stage, stage_reading(stage) && state->step % 4 < 2 ? 2 : 0)) return; /* turn the pages */
    if (setjmp(s->trap)) return;
    if (state->lock || state->player.action != 0x303) machine_fail(s, "checkpoint entry", retry);
    s->budget = STEP_BUDGET;
    put16(s, 0x802c18f8, retry);
    put32(s, 0x802ece20, 0x80111eac);
    put32(s, 0x80111eac + 0x6f4, 0);
    call_with(s, 0x8002830c, 0x15, 0x80035f38);
    state->step = state->retraces = 0;
    s->step = 1;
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
                         unsigned difficulty, StageMode mode, CampaignSave *save, bool resume, const Extension *extension)
{
    static const unsigned limits[] = {5, 9, 6, 8, 10, 5, 0, 0, 10, 9, 0, 0};
    if (number >= COUNT(limits) || (!limits[number] && number != ENDING) || retry > limits[number] || difficulty > 4 ||
        (extension && extension->image && extension->image_size < ROM_SIZE) || !cartridge_playable(rom, size))
        return NULL;
    const size_t extra = extension ? extension->state_size : 0;
    Stage *s = calloc(1, sizeof(*s) + extra);
    if (!s) return NULL;
    s->clean = rom;
    s->rom = extension && extension->image ? extension->image : rom;
    s->extension = extension;
    s->mode = mode;
    s->save = save;
    if (!sound_open(s, extension && extension->image ? extension->image_size : size) ||
        !machine_open(&s->machine, &mkmsz_host, &s->host, sizeof(*s) - offsetof(Stage, host) + extra)) {
        wess_bank_free(&s->bank);
        free(s);
        return NULL;
    }
    start(&s->machine, number, mode == TEMPLE_REGRESSION ? retry : 0, difficulty, resume);
    if (retry && mode != TEMPLE_REGRESSION && !*s->machine.error) place(&s->machine, retry);
    return s;
}

Stage *campaign_start(const uint8_t *rom, size_t size, unsigned number, unsigned retry, unsigned difficulty,
                      StageMode mode)
{
    return open_stage(rom, size, number, retry, difficulty, mode, NULL, false, NULL);
}

Stage *campaign_play(const uint8_t *rom, size_t size, unsigned number, unsigned retry, unsigned difficulty,
                     CampaignSave *save, bool resume)
{
    return open_stage(rom, size, number, retry, difficulty, CAMPAIGN_LIVE, save, resume, NULL);
}

Stage *campaign_extend(const uint8_t *rom, size_t size, unsigned number, unsigned retry, unsigned difficulty,
                       CampaignSave *save, bool resume, const Extension *extension)
{
    return open_stage(rom, size, number, retry, difficulty, CAMPAIGN_LIVE, save, resume, extension);
}

void stage_close(Stage *s)
{
    if (!s) return;
    machine_close(&s->machine);
    wess_bank_free(&s->bank);
    free(s);
}
const StageState *stage_state(const Stage *s)
{
    return &s->host.state;
}
const char *stage_error(const Stage *s)
{
    return s ? s->machine.error : "Cannot load clean USA Rev 0 ROM";
}
bool stage_shakes(const Stage *s)
{
    return s->pulse.on;
}

bool stage_reading(Stage *stage)
{
    return word_at(&stage->machine, 0x8009f6c0) != 0;
}

Machine *stage_machine(Stage *s)
{
    return &s->machine;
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

bool stage_step(Stage *stage, uint16_t p)
{
    if (!stage || *stage->machine.error) return false;
    Machine *s = &stage->machine;
    Hosted *host = &stage->host;
    /* The front end owns the machine now. Nothing below it can run on. */
    if (host->state.ended) {
        ++host->state.step;
        return true;
    }
    s->leave = 0;
    if (setjmp(s->trap)) {
        /* The front end was requested from below a recovered C caller. */
        if (s->leave != TITLE) return false;
        host->state.ended = true;
        ++host->state.step;
        return true;
    }
    pulse_step(&stage->pulse);
    s->step = host->state.step + 1;
    s->budget = STEP_BUDGET;
    const Extension *e = stage->extension;
    const uint16_t held = e && e->pad ? e->pad(s, p) : p;
    host->pad = (held & 0xff09) | ((held & 4) >> 1) | ((held & 2) << 1) | ((held & 0xe0) >> 1) | ((held & 16) << 3);
    host->armed = false;
    host->state.inventory = false;
    if (stage->mode != TEMPLE_REGRESSION) {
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
        if (i >= 8) machine_fail(s, "retrace stall", at);
        call(s, 0x80015950);
        ++host->state.retraces;
        at = advance(s, SPIN);
    }
    /* The original game-over and continue jobs own input until the
     * actual request to run the front end. A negative ID is also used
     * between stages and cannot identify this boundary. */
    if (at == TITLE) {
        host->state.ended = true;
        ++host->state.step;
        return true;
    }
    if (at != FRAME && at != FRAME_SKIPPED) machine_fail(s, "frame return", at);
    if (e && e->stepped) e->stepped(s);
    sample(s);
    sound_step(stage);
    ++host->state.step;
    return true;
}
