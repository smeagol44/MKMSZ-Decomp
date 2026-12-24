/* Exercise the exact private callback and queue with an unbound SDL stream.
 * Test-only inclusion avoids exposing the runtime's thread-owned state. */
#include "../audio/mixer.c"
#include <stdio.h>
#include <string.h>

#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x)) {                                                                                          \
            fprintf(stderr, "audio test line %d: %s (%s)\n", __LINE__, #x, SDL_GetError());                  \
            return false;                                                                                    \
        }                                                                                                    \
    } while (0)

static void tone(Mixer *m)
{
    static const int16_t wave[] = {0, 6000, 9000, 5000, -1000, -8000, -6000};
    WessSynthVoice *v = &m->synth.voices[0];
    v->active = 1;
    v->pcm = wave;
    v->length = v->loop_end = SDL_arraysize(wave);
    v->loop_count = UINT32_MAX;
    v->rate = 1.f;
    v->levelA = v->targetA = 16384;
    v->levelB = v->targetB = 8192;
    v->mixA = 32767;
}

static bool check(Mixer *m)
{
    SDL_AudioSpec spec = {SDL_AUDIO_S16, 2, WESS_OUTPUT_RATE};
    m->stream = SDL_CreateAudioStream(&spec, &spec);
    CHECK(m->stream && mixer_reset(m));
    mixer_levels(m, (MixerLevels){100, 100, 100, false});
    /* Six reference blocks. Use nonzero stereo to detect skipped or
     * duplicated samples across boundaries. */
    int16_t linear[6 * BLOCK * 2], split[6 * BLOCK * 2];
    tone(m);
    for (int i = 0; i < 6; ++i)
        render_block(m, linear + i * BLOCK * 2);
    CHECK(m->peak && linear[4] != linear[5]);
    CHECK(mixer_reset(m));
    tone(m);
    CHECK(SDL_SetAudioStreamGetCallback(m->stream, audio, m));
    int pos = 0;
    const int frames[] = {1, 0, 197, 71, 0, 2, 400, 433};
    for (unsigned i = 0; i < SDL_arraysize(frames); ++i) {
        int bytes = frames[i] * 4;
        if (!bytes) {
            int cursor = SDL_GetAtomicInt(&m->cursor);
            int queued = SDL_GetAudioStreamQueued(m->stream);
            audio(m, m->stream, 0, queued);
            CHECK(SDL_GetAtomicInt(&m->cursor) == cursor && SDL_GetAudioStreamQueued(m->stream) == queued);
        } else {
            CHECK(pos + 2 * frames[i] <= (int)SDL_arraysize(split));
            CHECK(SDL_GetAudioStreamData(m->stream, split + pos, bytes) == bytes);
            pos += 2 * frames[i];
        }
    }
    CHECK(pos == (int)SDL_arraysize(split) && !memcmp(linear, split, sizeof(linear)));
    CHECK(SDL_GetAtomicInt(&m->cursor) == 6 && !SDL_GetAudioStreamQueued(m->stream));
    /* Post a step-zero event two blocks late. Clamping in post would
     * incorrectly report this as on time. */
    Sound gain = {0};
    gain.kind = SOUND_MUSIC_GAIN;
    gain.params.level = 23;
    mixer_post(m, &gain);
    render_block(m, split);
    CHECK(m->seq.master_music == 23 && m->delayed == 1 && m->worst == 2);
    /* Require a real backlog of PCM plus a pending command and an
     * audible voice. The first pull after restart must produce silence. */
    gain.step = 60;
    mixer_post(m, &gain);
    audio(m, m->stream, 4, 4);
    CHECK(SDL_GetAudioStreamQueued(m->stream) > 0 && m->synth.voices[0].active);
    CHECK(SDL_GetAtomicInt(&m->read) != SDL_GetAtomicInt(&m->write));
    CHECK(mixer_reset(m));
    CHECK(!SDL_GetAudioStreamQueued(m->stream) && !SDL_GetAtomicInt(&m->cursor));
    CHECK(SDL_GetAtomicInt(&m->read) == SDL_GetAtomicInt(&m->write));
    CHECK(m->seq.master_music == 127 && !m->synth.voices[0].active);
    CHECK(SDL_GetAudioStreamData(m->stream, split, 4 * BLOCK) == 4 * BLOCK);
    for (int i = 0; i < 2 * BLOCK; i++)
        CHECK(!split[i]);
    /* The producer now runs seconds ahead of this device. Both
     * transitions must be delivered in order by the lead limit. */
    CHECK(mixer_reset(m));
    unsigned prior = m->retimed;
    gain.step = 90;
    mixer_post(m, &gain);
    gain.step++;
    gain.params.level = 42;
    mixer_post(m, &gain);
    CHECK(m->retimed == prior + 2 && m->trim == sound_tick(gain.step, m->hz));
    for (int i = 0; i < LEAD; i++)
        render_block(m, split);
    CHECK(m->seq.master_music == 127);
    render_block(m, split);
    CHECK(m->seq.master_music == 42 && SDL_GetAtomicInt(&m->read) == SDL_GetAtomicInt(&m->write));
    CHECK(m->delayed == 1 && !m->failed && !m->dropped);
    return true;
}

int main(void)
{
    Mixer *m = SDL_calloc(1, sizeof(*m));
    if (!m) return 1;
    m->hz = 30;
    bool ok = check(m);
    mixer_close(m);
    return !ok;
}
