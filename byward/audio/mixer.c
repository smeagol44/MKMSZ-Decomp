/* One producer in the simulation, one consumer on the SDL output clock.
 * Offline checks drain the same queue without an OS device. */
#include <byward/mixer.h>
#include <SDL3/SDL.h>

enum { CAPACITY = 512, BLOCK = SOUND_BLOCK, LEAD = 4 };
typedef struct {
    Sound command;
    unsigned due, deadline;
} Pending;
struct Mixer {
    SDL_AudioStream *stream;
    WessBank bank;
    WessSynth synth;
    WessSequencer seq;
    Pending queue[CAPACITY];
    SDL_AtomicInt read, write, cursor;
    /* Set by the menus, read once per block. Gains in 1/65536. */
    SDL_AtomicInt music_gain, effect_gain, mono, playing;
    unsigned dropped, delayed, worst, retimed, trim, music, effects, controls, peak, starts;
    unsigned hz;
    int music_tag;
    float master_gain;
    bool offline, failed, audio;
};

static void synth(void *data, unsigned tick, const WessOp *op)
{
    Mixer *m = data;
    (void)tick;
    if (op->kind == WESS_OP_START) ++m->starts;
    wess_synth_apply(&m->synth, op);
}

static void apply(Mixer *m, const Sound *c)
{
    if (c->kind == SOUND_PLAY) ++*(c->tag == m->music_tag ? &m->music : &m->effects);
    if (c->kind == SOUND_UPDATE) ++m->controls;
    sound_apply(&m->seq, c);
}

static void render_block(Mixer *m, int16_t *samples)
{
    unsigned cursor = (unsigned)SDL_GetAtomicInt(&m->cursor);
    int pos = SDL_GetAtomicInt(&m->read);
    int end = SDL_GetAtomicInt(&m->write);
    while (pos != end) {
        const Pending *p = &m->queue[pos];
        if (p->due > cursor) break;
        if (p->deadline < cursor) {
            ++m->delayed;
            if (cursor - p->deadline > m->worst) m->worst = cursor - p->deadline;
        }
        apply(m, &p->command);
        pos = (pos + 1) % CAPACITY;
    }
    SDL_SetAtomicInt(&m->read, pos);
    float block[BLOCK * 2] = {0};
    m->synth.music_gain = (float)SDL_GetAtomicInt(&m->music_gain) / 65536;
    m->synth.effect_gain = (float)SDL_GetAtomicInt(&m->effect_gain) / 65536;
    wess_tick(&m->seq);
    SDL_SetAtomicInt(&m->playing, m->seq.activeSlots);
    wess_synth_render(&m->synth, block, BLOCK);
    for (int i = 0; SDL_GetAtomicInt(&m->mono) && i < BLOCK * 2; i += 2)
        block[i] = block[i + 1] = (block[i] + block[i + 1]) / 2;
    for (int i = 0; i < BLOCK * 2; i++) {
        float x = block[i];
        samples[i] = (int16_t)(x > 32767 ? 32767 : x < -32768 ? -32768 : x);
        unsigned level = (unsigned)SDL_abs((int)samples[i]);
        if (level > m->peak) m->peak = level;
    }
    SDL_SetAtomicInt(&m->cursor, (int)(cursor + 1));
}

static void SDLCALL audio(void *data, SDL_AudioStream *stream, int need, int total)
{
    (void)total;
    Mixer *m = data;
    int16_t samples[BLOCK * 2];
    while (need > 0) {
        render_block(m, samples);
        if (!SDL_PutAudioStreamData(stream, samples, sizeof(samples))) {
            m->failed = true;
            break;
        }
        need -= (int)sizeof(samples);
    }
}

void mixer_post(void *data, const Sound *command)
{
    Mixer *m = data;
    int pos = SDL_GetAtomicInt(&m->write);
    int next = (pos + 1) % CAPACITY;
    if (next == SDL_GetAtomicInt(&m->read)) {
        ++m->dropped;
        return;
    }
    /* A slow device may advance fewer blocks than nominal wall time.
     * Never schedule live input more than LEAD blocks beyond its cursor.
     * Both clocks are monotone. Retain the original deadline to measure
     * missed onsets, including commands already late at publication. */
    unsigned deadline = sound_tick(command->step, m->hz) + LEAD;
    unsigned due = deadline;
    if (!m->offline) {
        unsigned limit = (unsigned)SDL_GetAtomicInt(&m->cursor) + LEAD;
        if (due > limit) {
            ++m->retimed;
            if (due - limit > m->trim) m->trim = due - limit;
            due = limit;
        }
    }
    m->queue[pos] = (Pending){*command, due, deadline};
    SDL_SetAtomicInt(&m->write, next);
}

/* A user restart is a hard cut. A normal WESS stop can leave voices
 * fading and cannot retract PCM already queued in SDL. Retain decoded
 * waves and lifetime diagnostics, reset everything on the session clock. */
bool mixer_reset(Mixer *m)
{
    if (!m) return true;
    if (m->stream && !SDL_LockAudioStream(m->stream)) return false;
    bool ok = !m->stream || SDL_ClearAudioStream(m->stream);
    if (ok) {
        SDL_SetAtomicInt(&m->cursor, 0);
        SDL_SetAtomicInt(&m->read, 0);
        SDL_SetAtomicInt(&m->write, 0);
        SDL_zeroa(m->synth.voices);
        wess_sequencer_init(&m->seq, &m->bank, synth, m);
    }
    if (m->stream && !SDL_UnlockAudioStream(m->stream)) return false;
    return ok;
}

void mixer_drain(Mixer *m, unsigned step, bool finish)
{
    if (!m || !m->offline) return;
    int16_t samples[BLOCK * 2];
    const unsigned end = sound_tick(step, m->hz) + (finish ? LEAD + 1 : 0);
    while ((unsigned)SDL_GetAtomicInt(&m->cursor) < end)
        render_block(m, samples);
}

MixerStats mixer_stats(Mixer *m)
{
    const int pending = CAPACITY + SDL_GetAtomicInt(&m->write) - SDL_GetAtomicInt(&m->read);
    return (MixerStats){m->music, m->effects,  m->controls, m->starts, m->peak, m->dropped,
                        m->delayed, m->worst, m->retimed, m->trim,   (unsigned)pending % CAPACITY,
                        (unsigned)SDL_GetAtomicInt(&m->playing), m->failed};
}

Mixer *mixer_open(const MixerConfig *config)
{
    Mixer *m = SDL_calloc(1, sizeof(*m));
    if (!m) return NULL;
    char error[160] = {0};
    m->offline = config->offline;
    m->hz = config->hz;
    m->music_tag = config->music_tag;
    if (!wess_bank_load(&m->bank, config->image, config->size, config->layout, error, sizeof(error)) ||
        !wess_synth_init(&m->synth, &m->bank, WESS_OUTPUT_RATE) || !wess_synth_prepare(&m->synth)) {
        SDL_SetError("WESS preparation failed %s", error);
        mixer_close(m);
        return NULL;
    }
    wess_sequencer_init(&m->seq, &m->bank, synth, m);
    mixer_levels(m, (MixerLevels){100, 100, 100, false});
    if (!m->offline && !mixer_connect(m)) {
        mixer_close(m);
        return NULL;
    }
    return m;
}

bool mixer_connect(Mixer *m)
{
    SDL_AudioSpec spec = {SDL_AUDIO_S16, 2, WESS_OUTPUT_RATE};
    if (!m || m->stream || !SDL_InitSubSystem(SDL_INIT_AUDIO)) return false;
    m->audio = true;
    m->stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, audio, m);
    if (!m->stream || !SDL_SetAudioStreamGain(m->stream, m->master_gain) ||
        !SDL_ResumeAudioStreamDevice(m->stream)) return false;
    m->offline = false;
    return true;
}

/* The block cursor stops with the device, so queued commands keep their
 * distance to it. */
void mixer_pause(Mixer *m, bool pause)
{
    if (!m || !m->stream) return;
    if (!(pause ? SDL_PauseAudioStreamDevice(m->stream) : SDL_ResumeAudioStreamDevice(m->stream)))
        SDL_Log("Audio pause: %s", SDL_GetError());
}

/* Squared, so that equal steps sound about equally large. */
static float gain(unsigned percent)
{
    float level = (float)percent / 100;
    return level * level;
}

void mixer_levels(Mixer *m, MixerLevels levels)
{
    if (!m) return;
    SDL_SetAtomicInt(&m->music_gain, (int)(gain(levels.music) * 65536));
    SDL_SetAtomicInt(&m->effect_gain, (int)(gain(levels.effects) * 65536));
    SDL_SetAtomicInt(&m->mono, levels.mono);
    m->master_gain = gain(levels.master);
    if (m->stream) SDL_SetAudioStreamGain(m->stream, m->master_gain);
}

void mixer_close(Mixer *m)
{
    if (!m) return;
    if (m->stream) SDL_DestroyAudioStream(m->stream);
    if (m->audio) SDL_QuitSubSystem(SDL_INIT_AUDIO);
    wess_synth_free(&m->synth);
    wess_bank_free(&m->bank);
    SDL_free(m);
}
