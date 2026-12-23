/* One producer in play_advance, one consumer on the SDL output clock.
 * Tag updates carry the bytes that were live at enqueue, never pointers.
 * The private verification driver drains the same queue without an OS device. */
#include "music.h"
#include <SDL3/SDL.h>
#include <stdio.h>

enum { CAPACITY = 512, BLOCK = 184, LEAD = 4 };
typedef struct {
    Sound command;
    unsigned due;
} Pending;
struct Music {
    SDL_AudioStream *stream;
    WessBank bank;
    WessSynth synth;
    WessSequencer seq;
    Pending queue[CAPACITY];
    SDL_AtomicInt read, write, cursor;
    unsigned base, dropped, delayed, music, effects, controls, peak, starts;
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
        if (p->due < cursor) ++m->delayed;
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
    unsigned cursor = (unsigned)SDL_GetAtomicInt(&m->cursor);
    unsigned target = m->base + audio_tick(command->step);
    m->queue[pos] = (Pending){*command, target + LEAD < cursor ? cursor : target + LEAD};
    SDL_SetAtomicInt(&m->write, next);
}

void music_start(Music *m, Stage *stage)
{
    if (!m) return;
    if (m->stream) SDL_LockAudioStream(m->stream);
    m->base = (unsigned)SDL_GetAtomicInt(&m->cursor);
    SDL_SetAtomicInt(&m->read, SDL_GetAtomicInt(&m->write));
    wess_stop_all(&m->seq);
    stage_listen(stage, post, m);
    if (m->stream) SDL_UnlockAudioStream(m->stream);
}

bool music_check(Music *m, unsigned step)
{
    if (!m || !m->offline) return true;
    int16_t samples[BLOCK * 2];
    unsigned end = audio_tick(step) + (step == TAPE_LENGTH ? LEAD + 1 : 0);
    while ((unsigned)SDL_GetAtomicInt(&m->cursor) < end)
        render_block(m, samples);
    if (step != TAPE_LENGTH) return true;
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

void music_close(Music *m)
{
    if (!m) return;
    if (m->stream) SDL_DestroyAudioStream(m->stream);
    printf("WESS music=%u effects=%u updates=%u starts=%u peak=%u dropped=%u delayed=%u failed=%d\n",
           m->music, m->effects, m->controls, m->starts, m->peak, m->dropped, m->delayed, m->failed);
    wess_synth_free(&m->synth);
    wess_bank_free(&m->bank);
    SDL_free(m);
}
