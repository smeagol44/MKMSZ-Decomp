#include "voice.h"
#include "donor.h"
#include <byward/sha256.h>
#include <stdlib.h>
#include <string.h>

/* An event names a patch, that a part, and that a recording with its book of
 * predictors. The game never uses these two chains. */
enum {
    PATCHES = 0x947cb8, PARTS = 0x948768, WAVES = 0x94c138, BOOKS = 0x950490, SAMPLES = 0x9b0650,
    DONOR_PARTS = 0x6e0, DONOR_WAVES = 0x2828, DONOR_BOOKS = 0x4f48, DONOR_SAMPLES = 0xab4370,
    PART_SIZE = 20, WAVE_SIZE = 24, BOOK_SIZE = 264, TRACK_SIZE = 32
};
typedef struct {
    int part, wave;
    uint32_t place, end; /* where the recording goes */
} Chain;
static const Chain toasty = {608, 533, 0xf6b5d0, 0xf6bdf0}, opening = {329, 319, 0xf6bdf0, 0xf6d810};

static void put(Image *image, const uint8_t *clean, const uint8_t *donor, const Chain *to, unsigned part)
{
    size_t size = 0;
    uint8_t *bank = donor_sound_bank(donor, &size), *data = image->data;
    const uint8_t *from = bank ? bank + DONOR_PARTS + PART_SIZE * part : NULL;
    const unsigned wave = from && from + PART_SIZE <= bank + size ? (unsigned)(from[10] << 8 | from[11]) : ~0u;
    if (wave > 0xffff || DONOR_BOOKS + BOOK_SIZE * (wave + 1) > size) {
        image_fail(image, "The Trilogy image is damaged", part);
        free(bank);
        return;
    }
    const uint8_t *record = bank + DONOR_WAVES + WAVE_SIZE * wave;
    const uint32_t start = DONOR_SAMPLES + ((uint32_t)record[0] << 24 | (uint32_t)record[1] << 16 | (uint32_t)record[2] << 8 | record[3]);
    const uint32_t length = (uint32_t)record[4] << 24 | (uint32_t)record[5] << 16 | (uint32_t)record[6] << 8 | record[7];
    const uint32_t part_at = PARTS + PART_SIZE * (uint32_t)to->part, wave_at = WAVES + WAVE_SIZE * (uint32_t)to->wave,
                   book_at = BOOKS + BOOK_SIZE * (uint32_t)to->wave;
    bool room = length <= to->end - to->place && start <= DONOR_SIZE && length <= DONOR_SIZE - start &&
                !memcmp(data + part_at, clean + part_at, PART_SIZE) && !memcmp(data + wave_at, clean + wave_at, WAVE_SIZE) &&
                !memcmp(data + book_at, clean + book_at, BOOK_SIZE);
    for (uint32_t i = to->place; room && i < to->end; ++i) room = data[i] == 0xff;
    if (!room) image_fail(image, "There is no room for a sound", to->place);
    else {
        memcpy(data + part_at, from, PART_SIZE);
        data[part_at + 10] = (uint8_t)(to->wave >> 8);
        data[part_at + 11] = (uint8_t)to->wave;
        memcpy(data + wave_at, record, WAVE_SIZE);
        image_put(image, wave_at, to->place - SAMPLES);
        memcpy(data + book_at, bank + DONOR_BOOKS + BOOK_SIZE * wave, BOOK_SIZE);
        memcpy(data + to->place, donor + start, length);
    }
    free(bank);
}

void image_toasty(Image *image, const uint8_t *clean, const uint8_t *donor)
{
    put(image, clean, donor, &toasty, 111);
    image_expect(image, 0x9798c8, 0xd1, 0x44); /* the patch of event 52, which has this part */
}

/* ---- Temple's opening ----------------------------------------------------- */

enum { FIRST_LINES = 6, OPENING_PATCH = 486,
       YOU_WILL_FAIL = 0x97a200, I_WILL_SUCCEED = 0x97a220, LAUGH = 0x97a240 /* the events' notes */ };
/* "Friendship", "Choose your destiny", "Excellent", "Superb", "Well done" and
 * Liu Kang's bicycle; three shouts of Rayden, a robot's run and Shao Kahn. */
static const struct {
    uint16_t event, part;
} voices[VOICES] = {{405, 249}, {427, 379}, {388, 269}, {354, 254}, {355, 255}, {330, 132}, {508, 23}, {509, 24}, {510, 25}, {35, 134}, {411, 264}};

static uint64_t draw(const char *domain, const char *seed)
{
    static const char all[] = "MKMSZR:TEMPLE-INTRO-AUDIO:V1";
    uint8_t digest[32];
    uint64_t value = 0;
    Sha s;
    sha_init(&s);
    sha_add(&s, (const uint8_t *)all, sizeof all); /* with the 0 at the end, as the other */
    sha_add(&s, (const uint8_t *)domain, (uint32_t)strlen(domain) + 1);
    sha_add(&s, (const uint8_t *)seed, (uint32_t)strlen(seed));
    sha_end(&s, digest);
    for (int i = 0; i < 8; ++i) value = value << 8 | digest[i];
    return value;
}

int voice_of_seed(const char *seed)
{
    return draw("SLOT", seed) % 2 ? FIRST_LINES + (int)(draw("AUDIO-2", seed) % (VOICES - FIRST_LINES))
                                  : (int)(draw("AUDIO-1", seed) % FIRST_LINES);
}

void image_voice(Image *image, const uint8_t *clean, const uint8_t *donor, int voice)
{
    size_t size = 0;
    uint8_t *track = donor_event(donor, voices[voice].event, &size);
    if (!track || size != TRACK_SIZE) image_fail(image, "The Trilogy image is damaged", voices[voice].event);
    else {
        put(image, clean, donor, &opening, voices[voice].part);
        const uint32_t to[2] = {voice < FIRST_LINES ? YOU_WILL_FAIL : LAUGH, voice < FIRST_LINES ? I_WILL_SUCCEED : LAUGH};
        for (int i = 0; i < 2; ++i) {
            memcpy(image->data + to[i], track, TRACK_SIZE);
            image_put(image, to[i], OPENING_PATCH);
        }
    }
    free(track);
}
