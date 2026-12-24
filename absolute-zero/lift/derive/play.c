/* Logs what every lifted function does while the game itself runs. One
 * machine interprets the original's instructions. The other runs a traced
 * native build (lift.py --trace --keep) of the same steps. derive.py reads
 * the logs together with those of generate.c. Generated state reaches code
 * that a play does not; a play has the long loops and the real data that
 * generated state misses.
 *
 *   play FUNCTIONS OUT IMAGE STAGE RETRY SEED STEPS FROM ACTIVATIONS CALLS
 *
 * SEED 0 plays the recorded campaign, any other a generated one. STAGE -1 is
 * the Temple regression. RETRY -1 enters a stage through its story, and -2
 * also turns every page at once. The first ACTIVATIONS of each function are
 * logged, each up to CALLS calls, starting at step FROM. So are those of the
 * next MORE times as many that reach a point which none before them did. A
 * log that reaches one after CALLS calls goes on to that place.
 *
 *   play --snapshot=PATH IMAGE STAGE RETRY STEPS
 *
 * writes guest memory after STEPS steps to PATH_OVERLAY. Both outputs come
 * from the owner's image and stay outside the repository.
 *
 * machine.c is built with BYWARD_WATCH here, so that every interpreted
 * instruction comes by. */
#include "record.h"
#include "../../tests/generated_play.h"

enum { RECORD = 0x720, RECORDS = 65, STACKS = RECORDS + 128, NESTING = 48, LONGEST = 5000000, MORE = 150, POINTS = 8192 };

typedef struct {
    uint32_t *words;
    size_t count, room;
    unsigned calls, needed; /* the last call before which it reached something new */
    size_t enough;          /* its length at the last call that counts anyway */
    bool full, fresh, dropped, cut;
} Log;

/* One call of a function that has not returned. */
typedef struct {
    int function;
    Word sp; /* on entry */
    Log *log;
    size_t result; /* where its last call's v0 and v1 go, 0 if known */
} Activation;

static Stage *game[2];
static Machine *machine[2]; /* the original, native */
static Activation active[2][STACKS][NESTING];
static int depth[2][STACKS];
static Log *logs[2][FUNCTIONS];
static unsigned entered[2][FUNCTIONS], activations, call_limit;
static bool finished[2][FUNCTIONS], recording;
static short *owner[9]; /* the function at each address, per bank */
static Word *target[FUNCTIONS];
static uint8_t *reached[FUNCTIONS]; /* native points, by any activation so far */

static void put(Log *l, uint32_t word)
{
    if (l->full) return;
    if (l->count == l->room) {
        l->room = l->room ? 2 * l->room : 256;
        l->words = realloc(l->words, 4 * l->room);
        if (!l->words) abort();
    }
    l->words[l->count++] = word;
}

static unsigned stack_of(Word sp)
{
    const Word in = sp - (0x80000000u + THREAD_AREA);
    return in < RECORDS * RECORD ? in / RECORD : RECORDS + (sp >> 14 & 127);
}

static void drop(Log *l)
{
    free(l->words);
    *l = (Log){.full = true, .dropped = true};
}

/* Ends a log after the last call that counts. `needed` is the native side's. */
static void cut(int side, Log *l, unsigned needed)
{
    size_t at = l->enough ? l->enough : l->count;
    if (l->cut || l->dropped) return;
    if (needed && l->enough) {
        unsigned n = 0;
        size_t i = 0;
        while (i < l->count && n < needed) {
            const uint32_t w = l->words[i], kind = w & 0xff000000u;
            if (w == START && !i) i += side ? 1 : 33;
            else if (kind == UNDER) i += 1 + (w & 0xffffff);
            else if (w == CALL) i += CALL_WORDS + l->words[i + CALL_WORDS - 1], ++n;
            else i += 2;
        }
        if (i > at) at = i < l->count ? i : l->count;
    }
    l->count = at;
    l->full = l->cut = true;
    uint32_t *less = realloc(l->words, 4 * (at ? at : 1));
    if (less) l->words = less, l->room = at;
}

/* The native side decides whether an activation told anything new. */
static void leave(int side, const Activation *a)
{
    if (!side || !a->log) return;
    if (!a->log->fresh && a->log - logs[1][a->function] >= (long)activations) drop(a->log);
    else cut(1, a->log, a->log->needed ? a->log->needed + 4 : 0);
}

static Activation *enter(Machine *s, int side, int k)
{
    const Word sp = s->cpu.r[29];
    const unsigned stack = stack_of(sp);
    int *n = &depth[side][stack];
    Activation *a = active[side][stack];
    while (*n && a[*n - 1].sp <= sp) leave(side, &a[--*n]); /* returned, or the thread started over */
    if (*n == NESTING) return NULL;
    a += (*n)++;
    *a = (Activation){k, sp, NULL, 0};
    const unsigned i = entered[side][k]++;
    if (recording && i < activations * MORE) {
        if (!logs[side][k]) logs[side][k] = calloc(activations * MORE, sizeof(Log));
        a->log = &logs[side][k][i];
    }
    return a;
}

static Activation *inside(Machine *s, int side, int k)
{
    const Word sp = s->cpu.r[29];
    const unsigned stack = stack_of(sp);
    int *n = &depth[side][stack];
    Activation *a = active[side][stack];
    while (*n && (a[*n - 1].sp < sp || (a[*n - 1].sp == sp && a[*n - 1].function != k)))
        leave(side, &a[--*n]);
    if (!*n || a[*n - 1].function != k) return NULL;
    a += *n - 1;
    if (a->log && a->result && !a->log->full) {
        a->log->words[a->result] = s->cpu.r[2];
        a->log->words[a->result + 1] = s->cpu.r[3];
    }
    a->result = 0;
    return a;
}

static void put_call(Machine *s, Activation *a, Word callee, unsigned limit)
{
    const Word *r = s->cpu.r, sp = r[29];
    Log *l = a->log;
    put(l, CALL);
    put(l, callee);
    put(l, sp);
    for (int i = 4; i < 8; i++) put(l, r[i]);
    for (int i = 16; i < 24; i++) put(l, r[i]);
    put(l, r[30]);
    put(l, r[31]);
    a->result = l->count;
    put(l, 0);
    put(l, 0);
    unsigned n = (a->sp + 16 - sp) / 4;
    if (n > FRAME_WORDS) n = 0;
    put(l, n);
    for (unsigned i = 0; i < n; i++) put(l, instruction(s, sp + 4 * i));
    /* What follows is kept only if it leads to something new. */
    if (++l->calls == limit || (!l->enough && l->count > 150 * (size_t)call_limit)) l->enough = l->count;
    if (l->count > LONGEST) l->full = true;
}

/* The original. Results are logged when the next instruction comes by. */
static struct {
    bool set;
    Word pc;
    Activation *of;
    Log *log;
    int function;
} last;

void byward_watch(Machine *s, Word pc)
{
    if (s != machine[0]) return;
    if (last.set) {
        last.set = false;
        const Word op = instruction(s, last.pc);
        put(last.log, VALUE | (last.pc - function[last.function].start) / 4);
        put(last.log, result_of(s, op));
        if (last.pc != function[last.function].start && is_call(instruction(s, last.pc - 4)) && last.of->log == last.log &&
            !last.log->full)
            put_call(s, last.of, pc, call_limit);
    }
    const int bank = pc < 0x802ece30u ? 0 : (int)s->bank - 0x9a;
    const Word at = (pc & 0xffffff) / 4;
    if (bank < 0 || bank > 8 || at >= RAM_SIZE / 4) return;
    const int k = owner[bank][at];
    if (k < 0) return;
    Activation *a;
    if (pc == function[k].start) {
        a = enter(s, 0, k);
        if (!a || !a->log) return;
        const unsigned n = function[k].frame / 4;
        put(a->log, START);
        for (int i = 0; i < 32; i++) put(a->log, s->cpu.r[i]);
        put(a->log, UNDER | n);
        for (unsigned i = 0; i < n; i++) put(a->log, instruction(s, s->cpu.r[29] - function[k].frame + 4 * i));
    } else {
        a = inside(s, 0, k);
    }
    if (!a || !a->log || a->log->full) return;
    last.set = true;
    last.pc = pc;
    last.of = a;
    last.log = a->log;
    last.function = k;
}

/* Native code. A traced build counts entries and reports points. */
void lift_entered(Machine *s, unsigned k)
{
    if (s != machine[1] || finished[1][k]) return;
    Activation *a = enter(s, 1, (int)k);
    if (a && a->log) put(a->log, START);
}

Word lift_event(Machine *s, unsigned id, Word value)
{
    const unsigned k = id >> 13, point = id & 8191;
    if (s != machine[1] || finished[1][k]) return value;
    Activation *a = inside(s, 1, (int)k);
    if (!a || !a->log || a->log->full) return value;
    if (!reached[k][point]) {
        reached[k][point] = a->log->fresh = true;
        a->log->needed = a->log->calls + 1;
    }
    put(a->log, VALUE | point);
    put(a->log, value);
    if (target[k][point]) put_call(s, a, target[k][point] == 1 ? 0 : target[k][point], call_limit + 4);
    return value;
}

static void discard(void *context, const Sound *event)
{
    (void)context, (void)event;
}

/* Memory outside the stacks. If it differs, the logs no longer pair up. */
static bool same_memory(void)
{
    const Machine *a = machine[0], *b = machine[1];
    for (unsigned page = 0; page < RAM_SIZE; page += 4096) {
        if (!memcmp(a->ram + page, b->ram + page, 4096)) continue;
        for (unsigned at = page; at < page + 4096; at += 4) {
            if (!memcmp(a->ram + at, b->ram + at, 4) || at >= HOST_AREA || machine_aside(&mkmsz_host.map, at) || at - 0x2e71f8 < 48 ||
                (at >= THREAD_AREA && at < THREAD_AREA_END))
                continue;
            const Word in = 0x80000000u + THREAD_AREA, size = THREAD_AREA_END - THREAD_AREA;
            if (big32(a->ram + at) - in < size && big32(b->ram + at) - in < size) continue;
            return false;
        }
    }
    return true;
}

static void finish_side(int side, unsigned k)
{
    finished[side][k] = true;
    if (side) return;
    short *map = owner[function[k].bank ? function[k].bank - 0x9a : 0];
    for (Word a = function[k].start; a < function[k].end; a += 4) map[(a & 0xffffff) / 4] = -1;
}

static void finish(unsigned k)
{
    finish_side(0, k);
    finish_side(1, k);
}

/* Stop looking at functions that have all their logs. */
static void retire(int side)
{
    static bool busy[FUNCTIONS];
    memset(busy, 0, sizeof busy);
    for (unsigned stack = 0; stack < STACKS; stack++)
        for (int i = 0; i < depth[side][stack]; i++) {
            const Activation *a = &active[side][stack][i];
            if (a->log && !a->log->full) busy[a->function] = true;
        }
    for (unsigned k = 0; k < functions; k++) {
        if (side) /* the original's half of what the native side dropped */
            for (unsigned i = 0; logs[0][k] && logs[1][k] && i < entered[1][k] && i < activations * MORE; i++) {
                if (logs[1][k][i].dropped && logs[0][k][i].words) drop(&logs[0][k][i]);
                if (logs[1][k][i].cut && logs[0][k][i].words) cut(0, &logs[0][k][i], logs[1][k][i].needed);
            }
        if (busy[k] || finished[side][k] || entered[side][k] < activations * MORE) continue;
        finish_side(side, k);
    }
}

static uint8_t *read_image(const char *path)
{
    FILE *in = fopen(path, "rb");
    uint8_t *rom = malloc(ROM_SIZE + 1);
    if (!in || !rom || fread(rom, 1, ROM_SIZE + 1, in) != ROM_SIZE) return NULL;
    fclose(in);
    return rom;
}

static Stage *start(uint8_t *rom, int stage, int retry)
{
    const bool story = retry < 0 || stage == ENDING; /* only live play has it */
    Stage *s = stage < 0 ? stage_open(rom, ROM_SIZE, retry)
                         : campaign_start(rom, ROM_SIZE, stage, story ? 0 : retry, 2, story ? CAMPAIGN_LIVE : CAMPAIGN_REFERENCE);
    if (s && story) stage_machine(s)->ram[0x291c0c] = 0; /* entered from the stage before */
    if (s && !*stage_error(s)) stage_listen(s, discard, NULL);
    return s;
}

static int write_snapshot(char **argv)
{
    uint8_t *rom = read_image(argv[2]);
    putenv("BYWARD_LIFT=off");
    Stage *s = rom ? start(rom, atoi(argv[3]), atoi(argv[4])) : NULL;
    for (int i = 0; s && i < atoi(argv[5]); i++)
        if (!stage_step(s, campaign_pad((unsigned)i))) return 1;
    if (!s) return 2;
    char path[1024];
    snprintf(path, sizeof path, "%s_%x", argv[1] + 11, stage_machine(s)->bank);
    FILE *out = fopen(path, "wb");
    const bool written = out && fwrite(stage_machine(s)->ram, 1, RAM_SIZE, out) == RAM_SIZE;
    return out && !fclose(out) && written ? 0 : 1;
}

static void write_logs(FILE *out)
{
    for (unsigned k = 0; k < functions; k++) {
        for (unsigned i = 0; logs[0][k] && logs[1][k] && i < activations * MORE; i++) {
            cut(0, &logs[0][k][i], logs[1][k][i].needed);
            cut(1, &logs[1][k][i], logs[1][k][i].needed ? logs[1][k][i].needed + 4 : 0);
        }
        const unsigned pairs = entered[0][k] < entered[1][k] ? entered[0][k] : entered[1][k];
        unsigned kept = 0;
        for (int pass = 0; pass < 2; pass++) {
            if (pass) {
                const uint32_t header[6] = {MAGIC, k, kept, kept};
                if (!kept) break;
                write_header(out, header);
            }
            for (unsigned i = 0; logs[0][k] && logs[1][k] && i < pairs && i < activations * MORE; i++) {
                const Log *a = &logs[0][k][i], *b = &logs[1][k][i];
                if (a->count <= 40 || !b->count || b->dropped) continue;
                if (!pass) {
                    ++kept;
                    continue;
                }
                const uint32_t head[5] = {i, (uint32_t)a->count, (uint32_t)b->count - 1, FAULTED, 0};
                fwrite(head, 4, 5, out);
                fwrite(a->words, 4, a->count, out);
                fwrite(b->words + 1, 4, b->count - 1, out); /* without its START */
            }
        }
    }
}

int main(int argc, char **argv)
{
    if (argc == 6 && !strncmp(argv[1], "--snapshot=", 11)) return write_snapshot(argv);
    if (argc != 11 || !read_functions(argv[1])) return 2;
    uint8_t *rom = read_image(argv[3]);
    const int stage = atoi(argv[4]), retry = atoi(argv[5]);
    const unsigned steps = (unsigned)atoi(argv[7]), from = (unsigned)atoi(argv[8]);
    unsigned seed = (unsigned)atoi(argv[6]), held = 0;
    const bool generated = seed != 0;
    uint16_t play = 0;
    if (!rom) return 2;
    activations = (unsigned)atoi(argv[9]);
    call_limit = (unsigned)atoi(argv[10]);
    for (int i = 0; i < 9; i++) {
        owner[i] = malloc(RAM_SIZE / 4 * sizeof(short));
        memset(owner[i], -1, RAM_SIZE / 4 * sizeof(short));
    }
    for (unsigned k = 0; k < functions; k++) {
        const Function *f = &function[k];
        target[k] = calloc(POINTS, sizeof(Word));
        reached[k] = calloc(POINTS, 1);
        for (unsigned i = 0; i < f->calls; i++) target[k][f->call_point[i]] = f->call_target[i] ? f->call_target[i] : 1;
        for (Word a = f->start; a < f->end; a += 4)
            owner[f->bank ? f->bank - 0x9a : 0][(a & 0xffffff) / 4] = (short)k;
    }
    if (getenv("ONLY")) { /* a file with the functions to log */
        FILE *in = fopen(getenv("ONLY"), "r");
        bool *chosen = calloc(functions, sizeof *chosen);
        for (unsigned k; in && fscanf(in, "%u", &k) == 1;)
            if (k < functions) chosen[k] = true;
        for (unsigned k = 0; k < functions; k++)
            if (!chosen[k]) finish(k);
        if (in) fclose(in);
        free(chosen);
    }
    putenv("BYWARD_LIFT=off");
    putenv("BYWARD_THREADS=off");
    game[0] = start(rom, stage, retry);
    putenv("BYWARD_LIFT=on");
    putenv("BYWARD_THREADS=on");
    game[1] = start(rom, stage, retry);
    if (!game[0] || !game[1]) return 1;
    machine[0] = stage_machine(game[0]);
    machine[1] = stage_machine(game[1]);
    machine[1]->lift.every = true; /* also what has no layout yet */
    unsigned i = 0;
    for (; i < steps; i++) {
        uint16_t pad = generated ? generated_pad(&seed, &held, &play) : campaign_pad(i);
        if (retry == -2 && stage_reading(game[1])) pad = i % 4 < 2 ? 2 : 0;
        if (i >= from && !recording) {
            recording = true;
            memset(depth, 0, sizeof depth);
            memset(entered, 0, sizeof entered);
        }
        if (i % 20 == 0) retire(0), retire(1);
        if (!stage_step(game[0], pad) || !stage_step(game[1], pad) || (i % 5 == 0 && !same_memory())) {
            fprintf(stderr, "stopped at step %u: %s | %s\n", i + 1, stage_error(game[0]), stage_error(game[1]));
            break;
        }
    }
    FILE *out = fopen(argv[2], "wb");
    if (!out) return 2;
    write_logs(out);
    return fclose(out) ? 1 : 0;
}
