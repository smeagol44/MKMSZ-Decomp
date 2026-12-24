/* One producer in play_advance, one consumer on the SDL output clock.
 * Tag updates carry the bytes that were live at enqueue, never pointers.
 * The private verification driver drains the same queue without an OS device. */
#include "music.h"
#include <SDL3/SDL.h>
#include <stdio.h>

enum { CAPACITY = 512, BLOCK = 184, LEAD = 4 };
typedef struct {
    Sound command;
    unsigned due, deadline;
} Pending;
struct Music {
    SDL_AudioStream *stream;
    WessBank bank;
    WessSynth synth;
    WessSequencer seq;
    Pending queue[CAPACITY];
    SDL_AtomicInt read, write, cursor;
    unsigned dropped, delayed, worst, retimed, trim, music, effects, controls, peak, starts;
    bool offline, failed;
};

static void synth(void *data, unsigned tick, const WessOp *op)
{
    Music *m = data;
    (void)tick;
    if (op->kind == WESS_OP_START) ++m->starts;
    wess_synth_apply(&m->synth, op);
}

static void apply(Music *m, const Sound *c)
{
    WessSequencer *seq = &m->seq;
    switch (c->kind) {
    case SOUND_PLAY:
        if (c->tag == 1)
            ++m->music;
        else
            ++m->effects;
        wess_play_with_params(seq, c->event, c->tag, &c->params);
        break;
    case SOUND_STOP:
        wess_stop_selected(seq, c->event, false);
        break;
    case SOUND_TAG:
        wess_stop_selected(seq, c->tag, true);
        break;
    case SOUND_UPDATE:
        ++m->controls;
        wess_update_tag(seq, c->tag, &c->params);
        break;
    case SOUND_ALL:
        wess_stop_all(seq);
        break;
    case SOUND_MUSIC_GAIN:
        seq->master_music = c->params.level;
        break;
    case SOUND_EFFECT_GAIN:
        seq->master_sfx = c->params.level;
        break;
    }
}

static void render_block(Music *m, int16_t *samples)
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
    wess_tick(&m->seq);
    wess_synth_render(&m->synth, block, BLOCK);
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
    Music *m = data;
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

static unsigned audio_tick(unsigned step)
{
    return (unsigned)((uint64_t)step * WESS_OUTPUT_RATE / (30 * BLOCK));
}

static void post(void *data, const Sound *command)
{
    Music *m = data;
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
    unsigned deadline = audio_tick(command->step) + LEAD;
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
 * waves and lifetime diagnostics, reset everything on the stage clock. */
static bool reset_stream(Music *m)
{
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

bool music_start(Music *m, Stage *stage)
{
    if (!m) return true;
    if (!reset_stream(m)) return false;
    stage_listen(stage, post, m);
    return true;
}

bool music_check(Music *m, unsigned step, unsigned length)
{
    if (!m || !m->offline) return true;
    int16_t samples[BLOCK * 2];
    unsigned end = audio_tick(step) + (step == length ? LEAD + 1 : 0);
    while ((unsigned)SDL_GetAtomicInt(&m->cursor) < end)
        render_block(m, samples);
    if (step != length) return true;
    if (length == CAMPAIGN_LENGTH) {
        if (!m->starts || !m->peak || m->music != 20 || m->effects != 12456 || m->controls != 27413 || m->dropped || m->delayed)
            return SDL_SetError("WESS campaign trace mismatch");
        return true;
    }
    if (m->music != 4 || m->effects != 446 || m->controls != 1517 || !m->starts || !m->peak || m->dropped ||
        m->delayed)
        return SDL_SetError("WESS trace mismatch");
    return true;
}

Music *music_open(const uint8_t *rom, bool offline)
{
    Music *m = SDL_calloc(1, sizeof(*m));
    if (!m) return NULL;
    char error[160] = {0};
    m->offline = offline;
    if (!wess_bank_load(&m->bank, rom, ROM_SIZE, error, sizeof(error)) ||
        !wess_synth_init(&m->synth, &m->bank, WESS_OUTPUT_RATE) || !wess_synth_prepare(&m->synth)) {
        SDL_SetError("WESS preparation failed %s", error);
        music_close(m);
        return NULL;
    }
    wess_sequencer_init(&m->seq, &m->bank, synth, m);
    if (!offline) {
        SDL_AudioSpec spec = {SDL_AUDIO_S16, 2, WESS_OUTPUT_RATE};
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO) ||
            !(m->stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, audio, m)) ||
            !SDL_ResumeAudioStreamDevice(m->stream)) {
            music_close(m);
            return NULL;
        }
    }
    return m;
}

/* The block cursor stops with the device, so queued commands keep their
 * distance to it. */
void music_pause(Music *m, bool pause)
{
    if (!m || !m->stream) return;
    if (!(pause ? SDL_PauseAudioStreamDevice(m->stream) : SDL_ResumeAudioStreamDevice(m->stream)))
        SDL_Log("Audio pause: %s", SDL_GetError());
}

/* Squared, so that equal steps sound about equally large. */
void music_volume(Music *m, unsigned percent)
{
    float level = (float)percent / 100;
    if (m && m->stream) SDL_SetAudioStreamGain(m->stream, level * level);
}

void music_close(Music *m)
{
    if (!m) return;
    if (m->stream) SDL_DestroyAudioStream(m->stream);
    int pending = (CAPACITY + SDL_GetAtomicInt(&m->write) - SDL_GetAtomicInt(&m->read)) % CAPACITY;
    printf("WESS music=%u effects=%u updates=%u starts=%u peak=%u dropped=%u delayed=%u worst_blocks=%u "
           "retimed=%u max_trim_blocks=%u pending=%d failed=%d\n",
           m->music, m->effects, m->controls, m->starts, m->peak, m->dropped, m->delayed, m->worst,
           m->retimed, m->trim, pending, m->failed);
    wess_synth_free(&m->synth);
    wess_bank_free(&m->bank);
    SDL_free(m);
}
