/* Media-free checks for the WESS audio foundations. A synthetic image places
 * one patch, waveform, loop, book and event at offsets of its own. No
 * cartridge data is used. */
#include <byward/wess.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(x) do { if (!(x)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x); failures++; } } while (0)

static void put32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v; }
static void put16(uint8_t *p, int v) { p[0] = (uint8_t)((unsigned)v >> 8); p[1] = (uint8_t)v; }

static const uint8_t frames[18] = {
    0x30, 0x12, 0x34, 0x56, 0x70, 0x9A, 0xBC, 0xDE, 0xF0,
    0x20, 0x7F, 0x80, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66};
static const int16_t book_coef[16] = {-1200, -900, -500, -200, 0, 100, 150, 120,
                                       2900, 2600, 2100, 1500, 900, 400, 50, -100};

#define TICK_LOG 64
static struct { unsigned tick; WessOp op; } log_ops[TICK_LOG];
static int log_count;
static WessSynth *live;
static void sink(void *context, unsigned tick, const WessOp *op)
{
    (void)context;
    if (log_count < TICK_LOG) { log_ops[log_count].tick = tick; log_ops[log_count].op = *op; log_count++; }
    if (live) wess_synth_apply(live, op);
}

static const WessLayout layout = {0x7C80, 0x9000, 0x8800, 0x8A00, 1, 0x80100000};
static uint8_t *image_with_event(size_t *size, int16_t loop_state[16])
{
    *size = 0x9000 + 32;
    uint8_t *m = calloc(*size, 1);
    uint8_t *sn = m + 0x007C80;
    memcpy(sn, "SN64", 4); put32(sn + 4, 2); put32(sn + 0x18, 0x178);
    put16(sn + 0x24, 1); put16(sn + 0x26, 4); put16(sn + 0x28, 1); put16(sn + 0x2A, 20); put16(sn + 0x2C, 1); put16(sn + 0x2E, 24);
    uint8_t *p = m + 0x007CB8;
    p[0] = 1; /* patch: one subpatch from 0 */
    uint8_t *s = m + 0x007CC0;
    s[0] = 50; s[1] = 127; s[2] = 64; s[4] = 60; s[6] = 0; s[7] = 127; s[8] = 2; s[9] = 2;
    put16(s + 12, 5); put16(s + 14, 0); put16(s + 16, 30); s[18] = 127; s[19] = 100;
    uint8_t *w = m + 0x007CD8;
    put32(w, 0); put32(w + 4, 18); put32(w + 12, 0); put32(w + 16, 0);
    uint8_t *lh = m + 0x007CF0;
    put16(lh, 1); put16(lh + 4, 1); put16(lh + 6, 1);
    uint8_t *loop = m + 0x007CF8;
    put32(loop, 16); put32(loop + 4, 32); put32(loop + 8, 0xFFFFFFFFu);
    for (int i = 0; i < 16; i++) put16(loop + 12 + 2 * i, loop_state[i]);
    uint8_t *book = m + 0x007D28;
    put32(book, 2); put32(book + 4, 1);
    for (int i = 0; i < 16; i++) put16(book + 8 + 2 * i, book_coef[i]);
    uint8_t *sq = m + 0x007E30;
    memcpy(sq, "SSEQ", 4); put32(sq + 4, 2); put16(sq + 0xE, 1); put32(sq + 0x18, 16);
    static const uint8_t stream[] = {0, 17, 60, 127, 10, 18, 60, 0, 34};
    put16(sq + 0x20, 1); put32(sq + 0x24, 20 + sizeof stream); put32(sq + 0x28, 0);
    uint8_t *t = sq + 0x30;
    t[6] = 127; t[7] = 64; put16(t + 10, 120); put16(t + 12, 120); put32(t + 16, sizeof stream);
    memcpy(t + 20, stream, sizeof stream);
    for (int i = 0; i < 128; i++) put16(m + 0x8800 + 2 * i, (int)lround(32767 * cos(i * 3.14159265358979 / 254)));
    memcpy(m + 0x9000, frames, sizeof frames);
    return m;
}

int main(int argc, char **argv)
{
    /* Projected resident numerics. */
    CHECK(wess_samples_for_usec(22047, 8333) == 184);
    CHECK(wess_aligned_samples_for_usec(22047, 5000) == 96);
    CHECK(wess_track_step(120, 120, 120) == 131072);
    CHECK(wess_pitch_ratio(0) == 1.0f);
    CHECK(fabsf(wess_pitch_ratio(1200) - 2.0f) < 1e-4f && fabsf(wess_pitch_ratio(-1200) - 0.5f) < 1e-4f);
    uint16_t fraction;
    CHECK(wess_ramp_rate(1, 100, 0, &fraction) == 32767 && fraction == 0xFFFF);
    int16_t whole = wess_ramp_rate(1.0, 16384.0, 4096, &fraction);
    float reached = wess_ramp_level(1.0f, 4096, whole, fraction);
    CHECK(reached > 14000.0f && reached < 19000.0f);
    uint32_t delta;
    const uint8_t vlq[] = {0x81, 0x80, 0x00, 0x05};
    CHECK(wess_delta(vlq, 4, &delta) == 3 && delta == 0x4000 && !wess_delta(vlq, 2, &delta));

    /* VADPCM: with a zero book the output is the scaled residual. */
    WessBook zero = {2, 1, {0}};
    int16_t history[2] = {0, 0}, out[16];
    wess_vadpcm_frame(&zero, frames, history, out);
    CHECK(out[0] == 8 && out[1] == 16 && out[6] == 56 && out[7] == 0 && out[8] == -56 && out[15] == 0);
    WessBook book = {2, 1, {0}};
    memcpy(book.coef, book_coef, sizeof book_coef);
    int16_t first[16], second[16];
    history[0] = history[1] = 0;
    wess_vadpcm_frame(&book, frames, history, first);
    wess_vadpcm_frame(&book, frames + 9, history, second);
    /* Second group, first sample: c0*s[6] + c1*s[7] + residual. */
    int64_t acc = (int64_t)book_coef[0] * first[6] + (int64_t)book_coef[8] * first[7] - 2048 * 56;
    CHECK(first[8] == (int16_t)(acc >= 0 ? acc / 2048 : -((-acc + 2047) / 2048)));

    size_t size;
    uint8_t *image = image_with_event(&size, second);
    WessBank bank;
    char error[128];
    CHECK(wess_bank_load(&bank, image, size, &layout, error, sizeof error));
    if (failures) { printf("bank: %s\n", error); return 1; }
    CHECK(bank.patch_count == 1 && bank.wave_count == 1 && bank.loop_count == 1 && bank.event_count == 1);
    CHECK(bank.events[0].tracks[0].length == 9 && bank.pan_gain[0] == 32767 && bank.pan_gain[127] == 0);
    int16_t *pcm;
    CHECK(wess_decode_wave(&bank, 0, &pcm) == 32);
    CHECK(!memcmp(pcm + 16, bank.loops[0].state, sizeof second));
    free(pcm);

    /* Sequencer: note on at tick 0, note off and end of track at tick 4. */
    WessSynth synth;
    CHECK(wess_synth_init(&synth, &bank, WESS_OUTPUT_RATE));
    live = &synth;
    WessSequencer seq;
    wess_sequencer_init(&seq, &bank, sink, NULL);
    CHECK(wess_play(&seq, 0, 0) == 1);
    float mix[184 * 2];
    double energy = 0;
    int ticks = 0;
    for (; ticks < 200 && wess_busy(&seq); ticks++) {
        wess_tick(&seq);
        memset(mix, 0, sizeof mix);
        wess_synth_render(&synth, mix, 184);
        for (int i = 0; i < 184 * 2; i++) energy += mix[i] * mix[i];
    }
    CHECK(log_count == 8);
    CHECK(log_ops[0].tick == 0 && log_ops[0].op.kind == WESS_OP_ALLOCATE && log_ops[0].op.value == 50);
    const WessOp *start = &log_ops[1].op;
    CHECK(start->kind == WESS_OP_START && start->rate == 1.0f && start->pan == 64 && start->usec == 5000);
    CHECK(start->level == (int)((((127u * 127 * 127 * 127) >> 13) * 127) >> 7));
    CHECK(log_ops[2].tick == 4 && log_ops[2].op.kind == WESS_OP_PRIORITY);
    CHECK(log_ops[3].op.kind == WESS_OP_RAMP && log_ops[3].op.usec == 30000);
    CHECK(log_ops[5].op.kind == WESS_OP_RAMP && log_ops[5].op.usec == 250000);
    CHECK(log_ops[6].op.kind == WESS_OP_STOP && log_ops[7].op.kind == WESS_OP_RELEASE);
    /* Retired on the first tick whose millisecond clock passes 41 + 250. */
    CHECK(log_ops[6].tick == 35);
    CHECK(energy > 1e6 && !synth.voices[0].active && !wess_busy(&seq));

    /* A tag change must not consume stream data or reach another tag. */
    wess_sequencer_init(&seq, &bank, sink, NULL);
    CHECK(wess_play(&seq, 0, 3) && wess_play(&seq, 0, 10));
    const uint8_t *cursor = seq.tracks[0].command;
    WessTrackParams change = {.flags = WESS_PARAM_LEVEL | WESS_PARAM_PAN | WESS_PARAM_BEND,
                              .level = 73, .pan = 37, .pitch_bend = -119};
    wess_request(&seq, WESS_UPDATE_TAG, 3, &change);
    CHECK(seq.tracks[0].level != 73);
    wess_tick(&seq);
    CHECK(seq.tracks[0].command != cursor && seq.tracks[0].level == 73);
    CHECK(seq.tracks[0].pan == 37 && seq.tracks[0].pitchBend == -119);
    CHECK(seq.tracks[1].pan != 37 && seq.tracks[1].pitchBend != -119);
    /* A stop waits for the next tick, spares what starts after it, and lets
     * the voice fade out. The game can ask how far that is. */
    CHECK(wess_event_status(&seq, 0) == 3 && wess_event_status(&seq, 1) == 0 && wess_tag_status(&seq, 9) == 1);
    wess_request(&seq, WESS_STOP_TAG, 3, NULL);
    CHECK(wess_tag_status(&seq, 3) == 3);
    CHECK(wess_play(&seq, 0, 3) == 3);
    wess_tick(&seq);
    CHECK(seq.tracks[0].stopped && !seq.tracks[1].stopped && !seq.tracks[2].stopped);
    CHECK(wess_tag_status(&seq, 3) == 3 && wess_tag_status(&seq, 10) == 3);
    wess_request(&seq, WESS_STOP_EVENT, 0, NULL);
    wess_tick(&seq);
    CHECK(wess_event_status(&seq, 0) == 2);
    for (ticks = 0; ticks < 60; ticks++) wess_tick(&seq);
    CHECK(!wess_busy(&seq) && wess_event_status(&seq, 0) == 1 && wess_tag_status(&seq, 3) == 1);

    /* A pause releases the voices and keeps the place in the stream. The
     * notes it cut off start again on resuming. Start afresh: the second
     * stop above left the first slot's count of running tracks short, which
     * the original never repairs either. */
    wess_sequencer_init(&seq, &bank, sink, NULL);
    CHECK(wess_play(&seq, 0, 5));
    wess_tick(&seq);
    CHECK(seq.activeVoices == 1);
    cursor = seq.tracks[0].command;
    wess_request(&seq, WESS_PAUSE_ALL, 0, NULL);
    for (ticks = 0; ticks < 120; ticks++) wess_tick(&seq);
    CHECK(wess_tag_status(&seq, 5) == 2 && !seq.activeVoices && seq.tracks[0].command == cursor);
    wess_request(&seq, WESS_RESUME_ALL, 0, NULL);
    wess_tick(&seq);
    CHECK(wess_tag_status(&seq, 5) == 3 && seq.activeVoices == 1);
    for (ticks = 0; ticks < 120; ticks++) wess_tick(&seq);
    CHECK(!wess_busy(&seq) && !seq.lost);

    /* Output contract: the writer refuses an existing file and leaves it intact. */
    const char *path = argc > 1 ? argv[1] : "wess_audio_test.wav";
    remove(path);
    int16_t tone[8] = {1, -1, 2, -2, 3, -3, 4, -4};
    CHECK(wess_output_available(path) && wess_write_wav(path, tone, 4, WESS_OUTPUT_RATE));
    CHECK(!wess_output_available(path) && !wess_write_wav(path, tone + 2, 2, WESS_OUTPUT_RATE));
    FILE *f = fopen(path, "rb");
    long length = -1;
    if (f) { fseek(f, 0, SEEK_END); length = ftell(f); fclose(f); }
    CHECK(length == 44 + 16);
    remove(path);

    /* One effect ahead of time: heard, from the middle, and over by itself. */
    size_t length_of = 0;
    bank.sfx[0].level = 127;
    int16_t *clip = wess_clip(&bank, 0, &length_of);
    CHECK(clip && length_of > 184 * 4 && length_of < 184 * 60 && length_of % 184 == 0);
    int loudest = 0;
    for (size_t i = 0; clip && i < length_of; ++i) {
        CHECK(abs(clip[2 * i] - clip[2 * i + 1]) <= abs(clip[2 * i]) / 32 + 1);
        if (abs(clip[2 * i]) > loudest) loudest = abs(clip[2 * i]);
    }
    CHECK(loudest > 10);
    free(clip);
    CHECK(!wess_clip(&bank, 1, &length_of) && !length_of);
    CHECK(wess_synth_prepare(&synth) && synth.pcm[0] && synth.pcm_length[0] == 32);

    wess_synth_free(&synth);
    wess_bank_free(&bank);
    free(image);
    printf(failures ? "wess_audio: %d failures\n" : "wess_audio: all checks passed\n", failures);
    return failures != 0;
}
