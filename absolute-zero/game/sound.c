/* The lab omits the sound driver entirely. Run the original constructors
 * with separate random state, so enabling sound cannot reroll enemy actions.
 * Capture the actual queue parameters by value. Never give audio a guest
 * pointer or let it read the stage concurrently. */
#include "guest.h"

/* The stock tables sit at the end of the resident image and in file space. */
const WessLayout mkmsz_sounds = {
    .module = 0x947C80, .samples = 0x9B0650, .pan_gain = 0xA9DA0, .sfx = 0xA2330, .sfx_count = WESS_SFX_COUNT};

void stage_listen(Stage *stage, SoundSink sink, void *context)
{
    Machine *s = &stage->machine;
    stage->sink = sink;
    stage->context = context;
    stage->host.sound_seed[0] = half_at(s, 0x802e823a);
    stage->host.sound_seed[1] = word_at(s, 0x800b7574);
    stage->host.sound_seed[2] = word_at(s, 0x800c11a4);
}

static WessTrackParams parameters(Machine *s, Word a)
{
    if (!a) return (WessTrackParams){0};
    return (WessTrackParams){word_at(s, a),
                             (uint8_t)byte_at(s, a + 4),
                             (uint8_t)byte_at(s, a + 5),
                             (int16_t)half_at(s, a + 6),
                             (int16_t)half_at(s, a + 8),
                             (uint8_t)byte_at(s, a + 10),
                             (uint8_t)byte_at(s, a + 11),
                             (uint16_t)half_at(s, a + 12),
                             word_at(s, a + 16)};
}

static void exchange_seed(Machine *s)
{
    Word *seed = stage_of(s)->host.sound_seed;
    const Word before[] = {half_at(s, 0x802e823a), word_at(s, 0x800b7574), word_at(s, 0x800c11a4)};
    put16(s, 0x802e823a, seed[0]);
    put32(s, 0x800b7574, seed[1]);
    put32(s, 0x800c11a4, seed[2]);
    memcpy(seed, before, sizeof(before));
}

static Word construct(Machine *s, Word pc)
{
    exchange_seed(s);
    const Word result = machine_call_aside(s, pc);
    exchange_seed(s);
    return result;
}

/* The mixer runs beside the machine, so a request leaves it for good. */
static void post(Machine *s, const Sound *e)
{
    const WessTrackParams *p = &e->params;
    const uint32_t words[] = {(uint32_t)e->kind, e->step, (uint32_t)e->event, (uint32_t)e->tag, p->flags, p->level, p->pan,
                              (uint16_t)p->patch, (uint16_t)p->pitch_bend, p->selector, p->control15, p->tempo, p->offset};
    if (machine_effect(s, words, sizeof(words) / sizeof(*words))) stage_of(s)->sink(stage_of(s)->context, e);
}

bool sound_service(Machine *s, Word pc, Word *value)
{
    Word *r = s->cpu.r;
    Sound e = {0};
    e.step = stage_of(s)->host.state.step;
    if (s->side && pc >= 0x800649f8 && pc < 0x80065388) return false;
    switch (pc) {
    case 0x80064b00:
    case 0x80064b98:
    case 0x80064c18:
    case 0x80064d08:
    case 0x80064dd0:
    case 0x80064ec8:
        construct(s, pc);
        return true;
    case 0x80064fa4:
    case 0x800650ec:
    case 0x80065200:
        *value = construct(s, pc);
        return true;
    case 0x8007ef30:
    case 0x8007ef50:
    case 0x80080a40:
    case 0x80080a88:
        e.kind = SOUND_PLAY;
        e.event = (int)r[4];
        e.tag = pc >= 0x80080a40 ? (int)r[5] : 0;
        if (pc == 0x80080a88 || pc == 0x8007ef50) e.params = parameters(s, r[pc == 0x80080a88 ? 6 : 5]);
        break;
    case 0x80064d78:
        if (r[4] >= WESS_SFX_COUNT) return true;
        e.kind = SOUND_STOP;
        e.event = (int)half_at(s, 0x800a1730 + 10 * r[4]);
        break;
    case 0x8007f548:
    case 0x800649f8:
        e.kind = SOUND_ALL;
        break;
    case 0x80081148:
        e.kind = SOUND_TAG;
        e.tag = (int)r[4];
        break;
    case 0x80080d40:
        e.kind = SOUND_UPDATE;
        e.tag = (int)r[4];
        e.params = parameters(s, r[5]);
        break;
    case 0x8007fcbc:
        e.kind = SOUND_MUSIC_GAIN;
        e.params.level = (uint8_t)r[4];
        break;
    case 0x8007fa70:
        e.kind = SOUND_EFFECT_GAIN;
        e.params.level = (uint8_t)r[4];
        break;
    default:
        return true;
    }
    post(s, &e);
    return true;
}
