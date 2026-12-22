/* Echo I timing experiment: voice mixer and test sound bank. Original code. */
#include "echo_mixer.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

static const char *k_names[STRAT_COUNT] = {
    "immediate", "push", "stamped_fixed", "stamped_anchor", "stamped_clock"
};

const char *echo_strategy_name(EchoStrategy s) { return k_names[s]; }

int echo_strategy_from_name(const char *name)
{
    for (int i = 0; i < STRAT_COUNT; i++)
        if (strcmp(name, k_names[i]) == 0) return i;
    return -1;
}

/* ---------------- ring ---------------- */

int echo_ring_push(EchoRing *r, const EchoCmd *c)
{
    uint32_t h = atomic_load_explicit(&r->head, memory_order_relaxed);
    uint32_t t = atomic_load_explicit(&r->tail, memory_order_acquire);
    if (h - t >= ECHO_RING_SIZE) return 0;               /* full: caller counts it */
    r->buf[h & (ECHO_RING_SIZE - 1)] = *c;
    atomic_store_explicit(&r->head, h + 1, memory_order_release);
    return 1;
}

int echo_ring_pop(EchoRing *r, EchoCmd *c)
{
    uint32_t t = atomic_load_explicit(&r->tail, memory_order_relaxed);
    uint32_t h = atomic_load_explicit(&r->head, memory_order_acquire);
    if (t == h) return 0;
    *c = r->buf[t & (ECHO_RING_SIZE - 1)];
    atomic_store_explicit(&r->tail, t + 1, memory_order_release);
    return 1;
}

/* ---------------- mixer ---------------- */

void echo_mixer_init(EchoMixer *m, EchoStrategy strat, const EchoSample *sounds,
                     int nsounds, int64_t latency_frames)
{
    memset(m, 0, sizeof(*m));
    m->strat = strat;
    m->sounds = sounds;
    m->nsounds = nsounds;
    m->latency = latency_frames;
    m->latency_ns = latency_frames * 1000000000LL / ECHO_OUT_RATE;
    m->clk_slope = (double)ECHO_OUT_RATE / 1e9;
    m->pause_at = m->resume_at = -1;
}

static int64_t clock_frame(const EchoMixer *m, int64_t wall_ns)
{
    return (int64_t)llround(m->clk_icept + m->clk_slope * (double)(wall_ns - m->clk_w0));
}

static int is_stamped(EchoStrategy s)
{
    return s == STRAT_STAMPED_CLOCK || s == STRAT_STAMPED_ANCHOR || s == STRAT_STAMPED_FIXED;
}

static void anchor(EchoMixer *m, int64_t simpos, int64_t block_start)
{
    m->offset = block_start + m->latency - simpos;
    m->anchored = 1;
    m->anchors++;
}

static void start_voice(EchoMixer *m, const EchoCmd *c, int64_t block_start)
{
    int64_t target = -1, start = block_start;
    if (is_stamped(m->strat)) {
        if (m->strat == STRAT_STAMPED_CLOCK) {
            target = clock_frame(m, c->wall_ns + m->latency_ns);
        } else {
            if (!m->anchored) anchor(m, (int64_t)c->tick * ECHO_SPT, block_start);
            target = (int64_t)(c->tick + 1) * ECHO_SPT + m->offset;   /* tick end */
        }
        start = target;
        if (start < block_start) {   /* late: play as soon as possible */
            start = block_start;
            m->late_count++;
            if (block_start - target > m->late_frames_max) m->late_frames_max = block_start - target;
        }
    }
    int slot = -1;
    for (int i = 0; i < ECHO_MAX_VOICES; i++)
        if (!m->v[i].active) { slot = i; break; }
    if (slot < 0) {                  /* steal the oldest voice */
        slot = 0;
        for (int i = 1; i < ECHO_MAX_VOICES; i++)
            if (m->v[i].start < m->v[slot].start) slot = i;
        m->voice_steals++;
    }
    const EchoSample *s = &m->sounds[c->sound];
    EchoVoice *v = &m->v[slot];
    v->active = 1;
    v->s = s;
    v->pos = 0.0;
    v->step = (double)s->rate / (double)ECHO_OUT_RATE * (double)c->pitch;
    v->gain = 0.5f;
    v->channel = c->probe ? 1 : 0;
    v->start = start;
    v->id = c->id;
    if (m->nplays < ECHO_MAX_LOG) {
        EchoPlayLog *l = &m->plays[m->nplays++];
        l->id = c->id; l->tick = c->tick; l->arrival = block_start;
        l->target = target; l->start = start;
    }
}

/* Audio clock model: fit frame = icept + slope * (wall - w0) over recent
 * render calls. This absorbs a device clock that runs faster or slower than
 * the wall clock, and callback timing jitter averages out over the window. */
static void clock_update(EchoMixer *m, int64_t now_ns, int64_t frame)
{
    m->clk_w[m->clk_i] = now_ns;
    m->clk_f[m->clk_i] = frame;
    m->clk_i = (m->clk_i + 1) % ECHO_CLOCK_POINTS;
    if (m->clk_n < ECHO_CLOCK_POINTS) m->clk_n++;
    m->clk_w0 = now_ns;
    if (m->clk_n < 16) {                       /* not enough data: nominal rate */
        m->clk_icept = (double)frame;
        m->clk_slope = (double)ECHO_OUT_RATE / 1e9;
        return;
    }
    double sw = 0, sf = 0, sww = 0, swf = 0;
    for (int i = 0; i < m->clk_n; i++) {
        double w = (double)(m->clk_w[i] - now_ns), f = (double)(m->clk_f[i] - frame);
        sw += w; sf += f; sww += w * w; swf += w * f;
    }
    double n = m->clk_n, den = n * sww - sw * sw;
    if (den <= 0) return;
    m->clk_slope = (n * swf - sw * sf) / den;
    m->clk_icept = (double)frame + (sf - m->clk_slope * sw) / n;
}

double echo_mixer_clock_rate(const EchoMixer *m)
{
    return m->clk_n >= 16 ? m->clk_slope * 1e9 : 0.0;
}

static void handle(EchoMixer *m, const EchoCmd *c, int64_t block_start)
{
    switch (c->type) {
    case CMD_PLAY:
        start_voice(m, c, block_start);
        break;
    case CMD_TICK:
        break;
    case CMD_ANCHOR:
        if (m->strat == STRAT_STAMPED_FIXED && m->anchored) break;  /* naive variant */
        if (is_stamped(m->strat)) anchor(m, c->simpos, block_start);
        break;
    case CMD_PAUSE:     /* stamped clock: pause where the sim paused, L later */
        if (m->strat == STRAT_STAMPED_CLOCK) {
            /* first frozen frame comes after the stamped instant, so a voice
             * stamped exactly at the pause still starts before it */
            int64_t f = clock_frame(m, c->wall_ns + m->latency_ns) + 1;
            m->pause_at = f > block_start ? f : block_start;
        } else m->paused = 1;
        break;
    case CMD_RESUME:
        if (m->strat == STRAT_STAMPED_CLOCK) {
            int64_t f = clock_frame(m, c->wall_ns + m->latency_ns);
            m->resume_at = f > block_start ? f : block_start;
        } else m->paused = 0;
        break;
    }
}

static inline float sample_at(const EchoSample *s, double pos)
{
    uint32_t i = (uint32_t)pos;
    float f = (float)(pos - (double)i);
    float a = s->pcm[i] * (1.0f / 32768.0f);
    float b = (i + 1 < s->len) ? s->pcm[i + 1] * (1.0f / 32768.0f) : 0.0f;
    return a + (b - a) * f;                             /* linear interpolation */
}

static void render_span(EchoMixer *m, float *out, int64_t S, int64_t from, int64_t to)
{
    for (int vi = 0; vi < ECHO_MAX_VOICES; vi++) {
        EchoVoice *v = &m->v[vi];
        if (!v->active) continue;
        int64_t first = v->start > from ? v->start : from;
        if (first >= to) continue;                      /* starts later */
        for (int64_t t = first; t < to; t++) {
            int k = (int)(t - S);
            if (t == v->start) {
                for (int lane = ECHO_MARK_LANE0; lane < ECHO_CHANNELS; lane++) {
                    float *mk = &out[k * ECHO_CHANNELS + lane];
                    if (*mk == 0.0f) { *mk = (float)(v->id + 1) / 4096.0f; break; }
                }
            }
            out[k * ECHO_CHANNELS + v->channel] += v->gain * sample_at(v->s, v->pos);
            v->pos += v->step;
            if (v->pos >= (double)(v->s->len - 1)) { v->active = 0; break; }
        }
    }
}

void echo_mixer_render(EchoMixer *m, float *out, int frames, int64_t now_ns)
{
    const int64_t S = m->frames_done, end = S + frames;
    memset(out, 0, sizeof(float) * (size_t)frames * ECHO_CHANNELS);
    if (m->strat == STRAT_STAMPED_CLOCK) clock_update(m, now_ns, S);

    EchoCmd c;
    while (echo_ring_pop(&m->ring, &c)) handle(m, &c, S);

    /* split the block where a stamped pause or resume lands */
    for (int64_t t = S; t < end;) {
        if (m->pause_at >= 0 && m->pause_at <= t) { m->paused = 1; m->pause_at = -1; }
        if (m->resume_at >= 0 && m->resume_at <= t && m->paused) { m->paused = 0; m->resume_at = -1; }
        int64_t span_end = end;
        if (m->pause_at > t && m->pause_at < span_end) span_end = m->pause_at;
        if (m->resume_at > t && m->resume_at < span_end) span_end = m->resume_at;
        if (m->paused) {
            /* audio clock keeps running and voices are frozen. With an
             * immediate pause, voices not yet started slide with the clock.
             * With a stamped pause, anything starting later was scheduled for
             * after the resume, so it stays where it is. */
            for (int i = 0; i < ECHO_MAX_VOICES; i++) {
                EchoVoice *v = &m->v[i];
                if (!v->active || v->start < t) continue;
                if (m->strat != STRAT_STAMPED_CLOCK) v->start += span_end - t;
                else if (v->start < span_end) v->start = span_end;  /* safety net */
            }
        } else {
            render_span(m, out, S, t, span_end);
        }
        t = span_end;
    }
    m->frames_done += frames;
}

/* ---------------- generated test sounds ---------------- */

static int16_t *make_tone(uint32_t rate, double hz, double seconds, double attack,
                          double release, uint32_t *len_out)
{
    uint32_t n = (uint32_t)(seconds * rate);
    int16_t *p = malloc(sizeof(int16_t) * n);
    for (uint32_t i = 0; i < n; i++) {
        double t = (double)i / rate, env = 1.0;
        if (t < attack) env = t / attack;
        if (seconds - t < release) env *= (seconds - t) / release;
        p[i] = (int16_t)lrint(30000.0 * env * sin(2.0 * M_PI * hz * t));
    }
    *len_out = n;
    return p;
}

void echo_make_sounds(EchoSample out[SND_COUNT])
{
    const uint32_t r = 22050;   /* source rate typical of N64 titles; resampled to 48 kHz */
    out[SND_CLICK].pcm = make_tone(r, 2000.0, 0.004, 0.0002, 0.003, &out[SND_CLICK].len);
    out[SND_TONE_A].pcm = make_tone(r, 440.0, 0.40, 0.005, 0.080, &out[SND_TONE_A].len);
    out[SND_TONE_B].pcm = make_tone(r, 660.0, 0.25, 0.005, 0.060, &out[SND_TONE_B].len);
    out[SND_TONE_C].pcm = make_tone(r, 1000.0, 0.15, 0.005, 0.040, &out[SND_TONE_C].len);
    out[SND_PROBE].pcm = make_tone(r, 800.0, 0.30, 0.005, 0.040, &out[SND_PROBE].len);
    for (int i = 0; i < SND_COUNT; i++) out[i].rate = r;
}
