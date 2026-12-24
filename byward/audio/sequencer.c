/* Native WESS N64 sequencer. Each function mirrors the matched resident
 * routine named beside it, with the same loop order, integer widths and
 * synthesizer calls. Addresses are kept as pointers into the bank instead
 * of 32-bit integers. The stock image only uses opcodes 7, 9, 12, 13, 17,
 * 18, 32, 34 and 35. The others are reproduced where the recovered code is
 * matched and simple, and otherwise documented in the README. */
#include <byward/wess.h>

#include <string.h>

#define OP_PATCH 7
#define OP_MARKER 19
#define OP_END_SEQUENCE 29
#define OP_COUNT 36
#define RETURN_DEPTH 8

/* Bytes per command, the table at 800A80A0. */
static const uint8_t command_length[OP_COUNT] = {
    0, 0, 0, 0, 0, 0, 0, 3, 2, 3, 2, 2, 2, 2, 2, 2, 2, 3, 2, 4, 5, 5, 2, 2, 3, 3, 3, 3, 1, 1, 3, 3, 3, 1, 1, 1};

static void emit(WessSequencer *seq, WessOp op) { if (seq->sink) seq->sink(seq->context, seq->tick, &op); }

/* A stream that ends inside a delta waits forever instead of running on. */
static const uint8_t *decode_delta(const WessBank *bank, const uint8_t *p, uint32_t *delta)
{
    const uint8_t *end = bank->memory + bank->memory_size;
    const size_t used = p < end ? wess_delta(p, (size_t)(end - p), delta) : 0;
    if (used) return p + used;
    *delta = 0xFFFFFFFFu;
    return end;
}

static unsigned voice_volume(const WessSequencer *seq, const WessVoice *v, const WessTrack *t)
{
    unsigned master = t->kind == 0 ? seq->master_sfx : seq->master_music;
    return (unsigned)v->velocity * v->subpatch->level * t->level * master >> 13;
}

static int voice_cents(const WessSequencer *seq, const WessVoice *v, const WessTrack *t)
{
    int adjust;
    if (!t->pitchBend) adjust = 0;
    else if (t->pitchBend > 0) adjust = (int)(v->subpatch->bend_up * t->pitchBend * 0.0122);
    else adjust = (int)(v->subpatch->bend_down * t->pitchBend * 0.0122);
    uint32_t cents = (uint32_t)seq->bank->waves[v->wave].tuning_cents + (uint32_t)adjust +
                     (uint32_t)((v->key - v->subpatch->key) * 100) - (uint32_t)v->subpatch->fine;
    return (int)(int32_t)cents;
}

/* wess_stop_track, 800849FC */
static void stop_track(WessSequencer *seq, WessTrack *t)
{
    WessSlot *slot = &seq->slots[t->slot];
    if (!t->stopped) {
        t->stopped = 1;
        if (!--slot->running) slot->playing = 0;
    }
    if (!t->reserved) {
        for (int i = 0; i < WESS_SLOT_TRACKS; i++)
            if (slot->indices[i] == t->index) { slot->indices[i] = 0xFF; break; }
        t->active = 0;
        seq->activeTracks--;
        if (!--slot->trackCount) { slot->active = 0; seq->activeSlots--; }
    }
    t->hasLimit = 0;
}

/* wess_retire_voice, 800876C4 */
static void retire_voice(WessSequencer *seq, WessVoice *v)
{
    emit(seq, (WessOp){.kind = WESS_OP_STOP, .voice = v->index});
    emit(seq, (WessOp){.kind = WESS_OP_RELEASE, .voice = v->index});
    WessTrack *t = &seq->tracks[v->track];
    seq->activeVoices--;
    t->voiceCount--;
    if (!t->voiceCount && t->stopped && !t->deferCleanup) stop_track(seq, t);
    v->active = v->releasing = v->attacking = 0;
}

/* wess_ramp_voice_off, 800877D8, and wess_release_voice, 8008789C */
static void ramp_off(WessSequencer *seq, WessVoice *v, int ms)
{
    emit(seq, (WessOp){.kind = WESS_OP_PRIORITY, .voice = v->index, .value = 0});
    emit(seq, (WessOp){.kind = WESS_OP_RAMP, .voice = v->index, .level = 0, .usec = ms * 1000});
    v->releasing = 1;
    v->attacking = 0;
    v->time = seq->elapsed_ms + (uint32_t)ms;
}

/* wess_start_voice, 80086344 */
static void start_voice(WessSequencer *seq, WessVoice *v)
{
    const WessTrack *t = &seq->tracks[v->track];
    int pan = 64;
    if (seq->stereo) {
        pan = t->pan + v->subpatch->pan - 64;
        if (pan > 127) pan = 127;
        if (pan < 0) pan = 0;
    }
    unsigned volume = v->subpatch->attack_level * voice_volume(seq, v, t) >> 7;
    emit(seq, (WessOp){.kind = WESS_OP_ALLOCATE, .voice = v->index, .value = v->priority < 128 ? v->priority : 127});
    emit(seq, (WessOp){.kind = WESS_OP_START, .voice = v->index, .wave = v->wave,
                       .rate = wess_pitch_ratio(voice_cents(seq, v, t)), .level = (uint16_t)volume,
                       .pan = pan, .control15 = t->control15, .usec = v->subpatch->attack_ms * 1000,
                       .kind_of_track = t->kind});
}

/* wess_bind_voice, 80087614 */
static void bind_voice(WessSequencer *seq, WessVoice *v, WessTrack *t, const WessSubpatch *s, uint8_t key, uint8_t velocity)
{
    v->active = 1; v->releasing = 0; v->attacking = 1;
    v->track = t->index; v->priority = s->priority; v->key = key; v->velocity = velocity;
    v->pendingRelease = 0; v->subpatch = s; v->wave = s->wave;
    v->time = seq->elapsed_ms;
    t->voiceCount++;
    seq->activeVoices++;
    start_voice(seq, v);
}

/* wess_select_voice, 80087AD8 */
static void select_voice(WessSequencer *seq, WessTrack *t, const WessSubpatch *s, uint8_t key, uint8_t velocity)
{
    uint32_t time = 0xFFFFFFFFu;
    int priority = 256, replace = 0;
    WessVoice *best = NULL;
    for (int i = 0; i < WESS_VOICES; i++) {
        WessVoice *v = &seq->voices[i];
        if (!v->active) { bind_voice(seq, v, t, s, key, velocity); replace = 0; break; }
        if (v->priority > s->priority) continue;
        if (v->priority < priority || (v->releasing ? (!best->releasing || v->time < time)
                                                    : (!best->releasing && v->time < time))) {
            replace = 1; priority = v->priority; time = v->time; best = v;
        }
    }
    if (replace) { retire_voice(seq, best); bind_voice(seq, best, t, s, key, velocity); }
}

static void note_on(WessSequencer *seq, WessTrack *t) /* 80087D14 */
{
    uint8_t key = t->command[1], velocity = t->command[2];
    const WessPatch *patch = &seq->bank->patches[t->patch];
    for (int i = 0; i < patch->count; i++) {
        const WessSubpatch *s = &seq->bank->subpatches[patch->first + i];
        if (key >= s->low && key <= s->high) select_voice(seq, t, s, key, velocity);
    }
}

static void note_off(WessSequencer *seq, WessTrack *t) /* 80087E94 */
{
    for (int i = 0; i < WESS_VOICES; i++) {
        WessVoice *v = &seq->voices[i];
        if (v->active && !v->releasing && t->command[1] == v->key && v->track == t->index) {
            if (t->releaseOnKeyUp) ramp_off(seq, v, v->subpatch->release_ms);
            else v->pendingRelease = 1;
        }
    }
}

static void change_pitch(WessSequencer *seq, WessTrack *t) /* 80086D04 */
{
    int16_t value = (int16_t)(uint16_t)(t->command[2] << 8 | t->command[1]);
    if (value == t->pitchBend) return;
    t->pitchBend = value;
    int remaining = t->voiceCount;
    for (int i = 0; remaining && i < WESS_VOICES; i++) {
        WessVoice *v = &seq->voices[i];
        if (v->active && v->track == t->index) {
            emit(seq, (WessOp){.kind = WESS_OP_RATE, .voice = v->index, .rate = wess_pitch_ratio(voice_cents(seq, v, t))});
            remaining--;
        }
    }
}

static void change_level(WessSequencer *seq, WessTrack *t) /* 80086FB8 */
{
    uint8_t value = t->command[1];
    if (t->level == value) return;
    t->level = value;
    int remaining = t->voiceCount;
    for (int i = 0; remaining && i < WESS_VOICES; i++) {
        WessVoice *v = &seq->voices[i];
        if (v->active && v->track == t->index) {
            emit(seq, (WessOp){.kind = WESS_OP_RAMP, .voice = v->index, .level = (int16_t)voice_volume(seq, v, t), .usec = 1000});
            remaining--;
        }
    }
}

static void change_pan(WessSequencer *seq, WessTrack *t) /* 800871DC */
{
    uint8_t value = t->command[1];
    if (t->pan == value) return;
    t->pan = value;
    if (!seq->stereo) return;
    int remaining = t->voiceCount;
    for (int i = 0; remaining && i < WESS_VOICES; i++) {
        WessVoice *v = &seq->voices[i];
        if (v->active && v->track == t->index) {
            int pan = t->pan + v->subpatch->pan - 64;
            pan = pan > 127 ? 127 : pan < 0 ? 0 : pan;
            emit(seq, (WessOp){.kind = WESS_OP_CONTROL, .voice = v->index, .value = pan});
            remaining--;
        }
    }
}

static void change_sustain(WessSequencer *seq, WessTrack *t) /* 80087380 */
{
    if (t->command[1]) { t->releaseOnKeyUp = 0; return; }
    t->releaseOnKeyUp = 1;
    int remaining = t->voiceCount;
    for (int i = 0; remaining && i < WESS_VOICES; i++) {
        WessVoice *v = &seq->voices[i];
        if (v->active && !v->releasing && v->track == t->index && v->pendingRelease) {
            v->pendingRelease = 0;
            ramp_off(seq, v, v->subpatch->release_ms);
            remaining--;
        }
    }
}

static void change_control15(WessSequencer *seq, WessTrack *t) /* 800874B8 */
{
    uint8_t value = t->command[1];
    if (t->control15 == value) return;
    t->control15 = value;
    int remaining = t->voiceCount;
    for (int i = 0; remaining && i < WESS_VOICES; i++) {
        WessVoice *v = &seq->voices[i];
        if (v->active && v->track == t->index) {
            emit(seq, (WessOp){.kind = WESS_OP_CONTROL, .voice = v->index, .value = value});
            remaining--;
        }
    }
}

/* wess_mute_track_voices, 80086B34, with wess_capture_note */
static void mute_voices(WessSequencer *seq, const WessTrack *t)
{
    int remaining = t->voiceCount;
    for (int i = 0; remaining && i < WESS_VOICES; i++) {
        WessVoice *v = &seq->voices[i];
        if (!v->active || v->track != t->index) continue;
        if (seq->capturing && !v->releasing && !v->pendingRelease && seq->noteCount < WESS_VOICES) {
            WessNote *n = &seq->notes[seq->noteCount++];
            memset(n, 0, sizeof *n);
            n->event = seq->slots[t->slot].event;
            n->track = t->index;
            n->key = v->key;
            n->velocity = v->velocity;
            n->subpatch = v->subpatch;
        }
        ramp_off(seq, v, seq->mute_ms);
        remaining--;
    }
}

/* wess_stop_voiced_track, 80086A9C. A track that already fades out starts
 * over, and its slot counts down once more, as in the original. */
static void stop_voiced_track(WessSequencer *seq, WessTrack *t)
{
    WessSlot *slot = &seq->slots[t->slot];
    mute_voices(seq, t);
    if (t->voiceCount) {
        t->stopped = 1;
        if (!--slot->running) slot->playing = 0;
    } else {
        stop_track(seq, t);
    }
}

static void poll_voices(WessSequencer *seq) /* 80086954 */
{
    int remaining = seq->activeVoices;
    for (int i = 0; remaining && i < WESS_VOICES; i++) {
        WessVoice *v = &seq->voices[i];
        if (!v->active) continue;
        if (v->releasing && v->time < seq->elapsed_ms) {
            retire_voice(seq, v);
        } else if (v->attacking && v->time + v->subpatch->attack_ms < seq->elapsed_ms) {
            /* wess_begin_voice_decay, 80087964. The stock flag at 800A8030
             * is zero, so only the state changes. */
            if (seq->decay_enabled) {
                const WessTrack *t = &seq->tracks[v->track];
                unsigned volume = v->subpatch->decay_level * voice_volume(seq, v, t) >> 7;
                emit(seq, (WessOp){.kind = WESS_OP_RAMP, .voice = v->index, .level = (int16_t)volume,
                                   .usec = v->subpatch->decay_ms * 1000});
            }
            v->attacking = 0;
        }
        remaining--;
    }
}

static void jump(WessTrack *t, int16_t label, int call)
{
    if (label < 0 || label >= t->labelCount) return;
    WessTrack *x = t;
    if (call) {
        if (x->depth >= RETURN_DEPTH) return;
        x->returns[x->depth++] = t->command + command_length[26];
    }
    t->command = t->data->stream + t->data->labels[label];
    t->delta = 0;
    t->skipAdvance = 1;
}

static void track_return(const WessBank *bank, WessTrack *t)
{
    WessTrack *x = t;
    if (!x->depth) return;
    t->command = decode_delta(bank, x->returns[--x->depth], &t->delta);
    t->delta = 0;
    t->skipAdvance = 1;
}

/* Apply fn to every track of the slot, as the 25 to 29 handlers do. */
static void for_slot(WessSequencer *seq, WessTrack *t, void (*fn)(WessSequencer *, WessTrack *, const WessTrack *))
{
    WessSlot *slot = &seq->slots[t->slot];
    int left = slot->trackCount;
    uint8_t copy[WESS_SLOT_TRACKS];
    memcpy(copy, slot->indices, sizeof copy);
    for (int i = 0; left && i < seq->bank->events[slot->event].track_count && i < WESS_SLOT_TRACKS; i++) {
        if (copy[i] == 0xFF) continue;
        fn(seq, &seq->tracks[copy[i]], t);
        left--;
    }
}

static int16_t operand16(const WessTrack *t, int i) { return (int16_t)(uint16_t)(t->command[i + 1] << 8 | t->command[i]); }
static void slot_tempo(WessSequencer *s, WessTrack *c, const WessTrack *t)
{ (void)s; c->tempo = operand16(t, 1); c->step = wess_track_step(120, c->pulsesPerBeat, c->tempo); }
static void slot_call(WessSequencer *s, WessTrack *c, const WessTrack *t) { (void)s; jump(c, operand16(t, 1), 1); }
static void slot_jump(WessSequencer *s, WessTrack *c, const WessTrack *t) { (void)s; jump(c, operand16(t, 1), 0); }
static void slot_return(WessSequencer *s, WessTrack *c, const WessTrack *t) { (void)t; track_return(s->bank, c); }
static void slot_stop(WessSequencer *s, WessTrack *c, const WessTrack *t) { (void)t; if (c->active && !c->stopped) stop_voiced_track(s, c); }

static void end_track(WessSequencer *seq, WessTrack *t) /* 80085B6C */
{
    if (t->loop && t->position >= 16) {
        t->skipAdvance = 1;
        t->command = decode_delta(seq->bank, t->data->stream, &t->delta);
    } else {
        stop_voiced_track(seq, t);
        if (t->reserved) t->skipAdvance = 1;
    }
}

static void gate_or_counter(WessTrack *t, int counter)
{
    WessTrack *x = t;
    uint8_t *value = (counter ? x->counters : x->gates) + (t->command[1] & 15);
    if (!*value) return;
    if (*value == 0xFF) *value = t->command[2];
    else if (counter) --*value;
    jump(t, operand16(t, 3), 0);
}

static void dispatch(WessSequencer *seq, WessTrack *t, int op)
{
    WessTrack *x = t;
    switch (op) {
    case 7: t->patch = operand16(t, 1); break;
    case 9: change_pitch(seq, t); break;
    case 12: change_level(seq, t); break;
    case 13: change_pan(seq, t); break;
    case 14: change_sustain(seq, t); break;
    case 15: change_control15(seq, t); break;
    case 17: note_on(seq, t); break;
    case 18: note_off(seq, t); break;
    case 20: gate_or_counter(t, 0); break;
    case 21: gate_or_counter(t, 1); break;
    case 22: if (t->command[1] == 0xFF) memset(x->gates, 0xFF, sizeof x->gates); else x->gates[t->command[1] & 15] = 0xFF; break;
    case 23: if (t->command[1] == 0xFF) memset(x->counters, 0xFF, sizeof x->counters); else x->counters[t->command[1] & 15] = 0xFF; break;
    case 24: x->counters[t->command[1] & 15] = t->command[2]; break;
    case 25: for_slot(seq, t, slot_tempo); break;
    case 26: for_slot(seq, t, slot_call); break;
    case 27: for_slot(seq, t, slot_jump); break;
    case 28: for_slot(seq, t, slot_return); break;
    case 29: for_slot(seq, t, slot_stop); break;
    case 30: slot_tempo(seq, t, t); break;
    case 31: jump(t, operand16(t, 1), 1); break;
    case 32: jump(t, operand16(t, 1), 0); break;
    case 33: track_return(seq->bank, t); break;
    case 34: end_track(seq, t); break;
    default: break; /* 8, 10, 11, 16, 19 marker (held in assembly), 35 */
    }
}

static void advance_tracks(WessSequencer *seq) /* wess_advance_tracks, 80085C8C */
{
    int remaining = seq->activeTracks;
    for (int i = 0; remaining && i < WESS_TRACKS; i++) {
        WessTrack *t = &seq->tracks[i];
        if (!t->active) continue;
        if (!t->stopped) {
            t->fraction += (uint32_t)t->step;
            t->position += t->fraction >> 16;
            t->elapsed += t->fraction >> 16;
            t->fraction &= 0xFFFF;
            if (t->hasLimit && t->position >= t->limit) {
                stop_voiced_track(seq, t);
            } else {
                while (t->elapsed >= t->delta && t->active && !t->stopped) {
                    t->elapsed -= t->delta;
                    /* Not the end of the stream: see WessBank.memory. */
                    int op = t->command < seq->bank->memory + seq->bank->memory_size ? *t->command : OP_END_SEQUENCE;
                    if (op >= OP_PATCH && op < OP_MARKER) {
                        dispatch(seq, t, op);
                        t->command = decode_delta(seq->bank, t->command + command_length[op], &t->delta);
                    } else if (op >= OP_MARKER && op < OP_COUNT) {
                        dispatch(seq, t, op);
                        if (t->active && !t->skipAdvance)
                            t->command = decode_delta(seq->bank, t->command + command_length[op], &t->delta);
                        else
                            t->skipAdvance = 0;
                    } else {
                        for_slot(seq, t, slot_stop);
                    }
                }
            }
        }
        remaining--;
    }
    poll_voices(seq);
}

void wess_sequencer_init(WessSequencer *seq, const WessBank *bank, WessOpSink sink, void *context)
{
    memset(seq, 0, sizeof *seq);
    seq->bank = bank;
    seq->sink = sink;
    seq->context = context;
    seq->master_sfx = 0x7F;   /* 800A81EC */
    seq->master_music = 0x7F; /* 800A81F0 */
    seq->stereo = 1;          /* 800A81F4 */
    seq->decay_enabled = 0;   /* 800A8030 */
    seq->mute_ms = 250;       /* 800A81F8 */
    for (int i = 0; i < WESS_TRACKS; i++) seq->tracks[i].index = (uint8_t)i;
    for (int i = 0; i < WESS_VOICES; i++) seq->voices[i].index = (uint8_t)i;
    for (int i = 0; i < WESS_SLOTS; i++) memset(seq->slots[i].indices, 0xFF, sizeof seq->slots[i].indices);
}

int wess_play(WessSequencer *seq, int event, int tag) { return wess_play_with_params(seq, event, tag, NULL); }

int wess_play_sfx(WessSequencer *seq, int sfx, int tag, int pan, int level_spread, int bend_spread)
{
    if (sfx < 0 || (unsigned)sfx >= seq->bank->sfx_count) return 0;
    const WessSfx *d = &seq->bank->sfx[sfx];
    WessTrackParams params = {WESS_PARAM_LEVEL | WESS_PARAM_PAN | WESS_PARAM_BEND, 0, 0, 0, 0, 0, 0, 0, 0};
    params.level = (uint8_t)(d->level + (d->level_range ? level_spread : 0));
    params.pan = (uint8_t)pan;
    params.pitch_bend = (int16_t)(uint16_t)(d->base_bend + (d->bend_range ? bend_spread : 0));
    return wess_play_with_params(seq, d->sequence, tag, &params);
}

/* wess_claim_slot, 8007EC4C */
int wess_play_with_params(WessSequencer *seq, int event, int tag, const WessTrackParams *params)
{
    if (event < 0 || event >= seq->bank->event_count) return 0;
    const WessEvent *e = &seq->bank->events[event];
    if (!e->track_count) return 0;
    int s = 0;
    while (s < WESS_SLOTS && seq->slots[s].active) s++;
    if (s == WESS_SLOTS) return 0;
    WessSlot *slot = &seq->slots[s];
    int remaining = e->track_count > WESS_SLOT_TRACKS ? WESS_SLOT_TRACKS : e->track_count;
    int assigned = 0, cursor = 0;
    for (int i = 0; i < WESS_TRACKS && remaining; i++) {
        WessTrack *t = &seq->tracks[i];
        if (t->active) continue;
        const WessTrackData *d = &e->tracks[assigned];
        uint8_t index = t->index;
        memset(t, 0, sizeof *t);
        memset(t->gates, 0xFF, sizeof t->gates);
        memset(t->counters, 0xFF, sizeof t->counters);
        /* wess_initialize_track, 8007E90C, without parameter overrides */
        t->index = index; t->slot = (uint8_t)s; t->active = 1; t->releaseOnKeyUp = 1;
        t->kind = d->kind; t->pulsesPerBeat = d->pulses_per_beat; t->labelCount = d->label_count;
        t->mask = d->mask; t->level = d->level; t->pan = d->pan; t->patch = d->patch;
        t->pitchBend = d->pitch_bend; t->tempo = d->tempo; t->control15 = d->control15;
        unsigned flags = params ? params->flags : 0;
        if (flags & WESS_PARAM_LEVEL) t->level = params->level;
        if (flags & WESS_PARAM_PAN) t->pan = params->pan;
        if (flags & WESS_PARAM_PATCH) t->patch = params->patch;
        if (flags & WESS_PARAM_BEND) t->pitchBend = params->pitch_bend;
        if (flags & WESS_PARAM_SELECTOR) t->deferCleanup = params->selector < 8 && (t->mask >> params->selector & 1);
        if (flags & WESS_PARAM_TEMPO) t->tempo = (int16_t)params->tempo;
        if (flags & WESS_PARAM_LIMIT) { t->limit = params->offset; t->hasLimit = 1; }
        if (flags & WESS_PARAM_LOOP) t->loop = 1;
        if (flags & WESS_PARAM_CONTROL15) t->control15 = params->control15;
        if (t->patch < 0 || t->patch >= seq->bank->patch_count) t->patch = d->patch;
        t->step = wess_track_step(120, t->pulsesPerBeat, t->tempo);
        t->data = d;
        /* wess_bind_stream, 8007EBD8 */
        t->command = decode_delta(seq->bank, d->stream, &t->delta);
        slot->running++;
        slot->trackCount++;
        seq->activeTracks++;
        slot->indices[cursor++] = index;
        assigned++;
        remaining--;
    }
    if (!assigned) return 0;
    slot->event = (int16_t)event;
    slot->tag = tag;
    slot->playing = 1;
    slot->active = 1;
    seq->activeSlots++;
    return s + 1;
}

/* ---- Requests ---- */

static bool selects(const WessSlot *slot, WessRequestKind kind, int id)
{
    switch (kind) {
    case WESS_STOP_EVENT:
    case WESS_PAUSE_EVENT:
    case WESS_RESUME_EVENT: return slot->event == id;
    case WESS_STOP_TAG:
    case WESS_UPDATE_TAG: return slot->tag == id;
    default: return true;
    }
}

static bool has_event(const WessSequencer *seq, int event)
{
    return event >= 0 && event < seq->bank->event_count && seq->bank->events[event].track_count;
}

/* The wess_queue_* routines. A slot is marked now, so that a sound started
 * after the request isn't touched by it. */
void wess_request(WessSequencer *seq, WessRequestKind kind, int id, const WessTrackParams *params)
{
    if ((kind == WESS_STOP_EVENT || kind == WESS_PAUSE_EVENT || kind == WESS_RESUME_EVENT) && !has_event(seq, id)) return;
    for (int i = 0; i < WESS_SLOTS; i++) {
        WessSlot *slot = &seq->slots[i];
        if (!slot->active || !selects(slot, kind, id)) continue;
        switch (kind) {
        case WESS_STOP_ALL:
        case WESS_STOP_EVENT:
        case WESS_STOP_TAG:
            slot->stopPending = 1;
            slot->pausePending = slot->resumePending = 0;
            break;
        case WESS_PAUSE_ALL:
        case WESS_PAUSE_EVENT: slot->pausePending = 1; break;
        case WESS_RESUME_ALL:
        case WESS_RESUME_EVENT: slot->resumePending = 1; break;
        default: break;
        }
    }
    if (seq->waiting == WESS_REQUESTS) {
        seq->lost++;
        return;
    }
    /* Field by field: states are compared as bytes, padding included. */
    WessRequest *r = &seq->requests[seq->waiting++];
    memset(r, 0, sizeof *r);
    r->kind = kind;
    r->id = id;
    if (!params) return;
    r->params.flags = params->flags;
    r->params.level = params->level;
    r->params.pan = params->pan;
    r->params.patch = params->patch;
    r->params.pitch_bend = params->pitch_bend;
    r->params.selector = params->selector;
    r->params.control15 = params->control15;
    r->params.tempo = params->tempo;
    r->params.offset = params->offset;
}

/* wess_pause_track and wess_resume_track */
static void pause_track(WessSequencer *seq, WessTrack *t)
{
    WessSlot *slot = &seq->slots[t->slot];
    if (t->stopped) return;
    t->deferCleanup = 1;
    t->stopped = 1;
    if (!--slot->running) slot->playing = 0;
}

static void resume_track(WessSequencer *seq, WessTrack *t)
{
    WessSlot *slot = &seq->slots[t->slot];
    if (!t->stopped) return;
    t->deferCleanup = 0;
    t->stopped = 0;
    if (++slot->running) slot->playing = 1;
}

/* wess_replay_captured_notes */
static void replay_notes(WessSequencer *seq, WessTrack *t)
{
    for (int i = 0; i < seq->noteCount; i++) {
        WessNote *n = &seq->notes[i];
        if (n->track != t->index || n->event != seq->slots[t->slot].event || !n->subpatch) continue;
        select_voice(seq, t, n->subpatch, n->key, n->velocity);
        n->subpatch = NULL;
    }
}

/* Run one of the driver's own commands with operands from the caller, as
 * wess_update_track_params does. The stream does not advance. */
static void command(WessSequencer *seq, WessTrack *t, void (*fn)(WessSequencer *, WessTrack *), int first, int second)
{
    const uint8_t *saved = t->command, operands[3] = {0, (uint8_t)first, (uint8_t)second};
    t->command = operands;
    fn(seq, t);
    t->command = saved;
}

static void update_track(WessSequencer *seq, WessTrack *t, const WessTrackParams *p)
{
    if (p->flags & WESS_PARAM_LEVEL) command(seq, t, change_level, p->level, 0);
    if (p->flags & WESS_PARAM_PAN) command(seq, t, change_pan, p->pan, 0);
    if ((p->flags & WESS_PARAM_PATCH) && p->patch >= 0 && p->patch < seq->bank->patch_count) t->patch = p->patch;
    if (p->flags & WESS_PARAM_BEND) command(seq, t, change_pitch, p->pitch_bend & 0xFF, (uint16_t)p->pitch_bend >> 8);
    if (p->flags & WESS_PARAM_SELECTOR) t->deferCleanup = p->selector < 8 && (t->mask >> p->selector & 1);
    if (p->flags & WESS_PARAM_TEMPO) {
        t->tempo = (int16_t)p->tempo;
        t->step = wess_track_step(120, t->pulsesPerBeat, t->tempo);
    }
    if (p->flags & WESS_PARAM_LIMIT) {
        t->limit = t->position + p->offset;
        t->hasLimit = 1;
    }
    if (p->flags & WESS_PARAM_LOOP) t->loop = 1;
}

/* wess_apply_sfx_level and wess_apply_music_level */
static void relevel(WessSequencer *seq, WessTrack *t, int kind)
{
    if (t->kind != kind) return;
    uint8_t level = t->level;
    t->level = 0;
    command(seq, t, change_level, level, 0);
}

/* The wess_apply_* routines, slot by slot. */
static void apply(WessSequencer *seq, const WessRequest *r)
{
    if (r->kind == WESS_EFFECT_LEVEL) seq->master_sfx = r->params.level;
    if (r->kind == WESS_MUSIC_LEVEL) seq->master_music = r->params.level;
    if (r->kind == WESS_PAUSE_ALL) {
        seq->capturing = true;
        seq->noteCount = 0;
    }
    for (int i = 0; i < WESS_SLOTS; i++) {
        WessSlot *slot = &seq->slots[i];
        if (!slot->active || !selects(slot, r->kind, r->id)) continue;
        switch (r->kind) {
        case WESS_STOP_ALL:
        case WESS_STOP_EVENT:
        case WESS_STOP_TAG:
            if (!slot->stopPending) continue;
            slot->stopPending = 0;
            break;
        case WESS_PAUSE_ALL:
        case WESS_PAUSE_EVENT:
            if (!slot->pausePending) continue;
            slot->pausePending = 0;
            break;
        case WESS_RESUME_ALL:
        case WESS_RESUME_EVENT:
            if (!slot->resumePending) continue;
            slot->resumePending = 0;
            break;
        default: break;
        }
        for (int j = 0, left = slot->trackCount; left && j < WESS_SLOT_TRACKS; j++) {
            if (slot->indices[j] == 0xFF) continue;
            WessTrack *t = &seq->tracks[slot->indices[j]];
            left--;
            switch (r->kind) {
            case WESS_STOP_ALL:
            case WESS_STOP_EVENT:
            case WESS_STOP_TAG: stop_voiced_track(seq, t); break;
            case WESS_PAUSE_ALL:
                mute_voices(seq, t);
                pause_track(seq, t);
                break;
            case WESS_PAUSE_EVENT:
                pause_track(seq, t);
                mute_voices(seq, t);
                break;
            case WESS_RESUME_ALL:
                resume_track(seq, t);
                replay_notes(seq, t);
                break;
            case WESS_RESUME_EVENT: resume_track(seq, t); break;
            case WESS_UPDATE_TAG: update_track(seq, t, &r->params); break;
            case WESS_EFFECT_LEVEL: relevel(seq, t, WESS_EFFECT); break;
            case WESS_MUSIC_LEVEL: relevel(seq, t, WESS_MUSIC); break;
            }
        }
    }
    seq->capturing = false;
}

/* The last matching slot decides, as in the original loops. */
static int status(const WessSequencer *seq, WessRequestKind by, int id)
{
    int result = 1;
    for (int i = 0; i < WESS_SLOTS; i++) {
        const WessSlot *slot = &seq->slots[i];
        if (slot->active && selects(slot, by, id)) result = slot->playing ? 3 : 2;
    }
    return result;
}

int wess_event_status(const WessSequencer *seq, int event)
{
    return has_event(seq, event) ? status(seq, WESS_STOP_EVENT, event) : 0;
}

int wess_tag_status(const WessSequencer *seq, int tag)
{
    return status(seq, WESS_STOP_TAG, tag);
}

void wess_tick(WessSequencer *seq) /* wess_tick_service, 80083D38 */
{
    seq->ticks++;
    seq->fraction += 0x85555;
    seq->elapsed_ms += seq->fraction >> 16;
    seq->fraction &= 0xFFFF;
    for (unsigned i = 0; i < seq->waiting; i++) apply(seq, &seq->requests[i]); /* wess_drain_queue */
    seq->waiting = 0;
    advance_tracks(seq);
    seq->tick++;
}

int wess_busy(const WessSequencer *seq) { return seq->activeTracks || seq->activeVoices; }
