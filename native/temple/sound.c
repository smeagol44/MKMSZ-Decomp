/* The lab omits the sound driver entirely. Run the original constructors
 * with separate random state, so enabling sound cannot reroll enemy actions.
 * Capture the actual queue parameters by value. Never give audio a guest
 * pointer or let it read the stage concurrently. */
#include "machine.h"

void stage_listen(Stage *s, SoundSink sink, void *context)
{
    s->sink = sink;
    s->context = context;
    s->sound_seed[0] = half_at(s, 0x802e823a);
    s->sound_seed[1] = word_at(s, 0x800b7574);
    s->sound_seed[2] = word_at(s, 0x800c11a4);
}

static WessTrackParams parameters(Stage *s, Word a)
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

static void exchange_seed(Stage *s)
{
    Word before[] = {half_at(s, 0x802e823a), word_at(s, 0x800b7574), word_at(s, 0x800c11a4)};
    put16(s, 0x802e823a, s->sound_seed[0]);
    put32(s, 0x800b7574, s->sound_seed[1]);
    put32(s, 0x800c11a4, s->sound_seed[2]);
    memcpy(s->sound_seed, before, sizeof(before));
}

static Word construct(Stage *s, Word pc)
{
    Registers saved = s->cpu;
    /* Fifth argument to 80064B98 is on the incoming O32 stack. */
    Word stack = SOUND_STACK;
    if (s->lift.journal_on) lift_journal(s, stack, 32);
    memcpy(span(s, stack, 32), span(s, saved.r[29], 32), 32);
    s->cpu.r[29] = stack;
    s->cpu.r[31] = 0x80000000u + RETURN_PC;
    s->in_sound = true;
    exchange_seed(s);
    if (execute(s, pc) != RETURN_PC) fail(s, "audio constructor", pc);
    exchange_seed(s);
    s->in_sound = false;
    Word result = s->cpu.r[2];
    s->cpu = saved;
    s->pc = pc;
    return result;
}

bool sound_service(Stage *s, Word pc, Word *value)
{
    Word *r = s->cpu.r;
    Sound e = {0};
    e.step = s->state.step;
    if (s->in_sound && pc >= 0x800649f8 && pc < 0x80065388) return false;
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
    if (s->lift.verify) {
        const uint32_t fields[] = {(uint32_t)e.kind, (uint32_t)e.event, (uint32_t)e.tag, e.step};
        for (unsigned i = 0; i < 4; i++)
            s->lift.sound_hash = (s->lift.sound_hash ^ fields[i]) * 16777619u;
    }
    if (!s->lift.mute) s->sink(s->context, &e);
    return true;
}
