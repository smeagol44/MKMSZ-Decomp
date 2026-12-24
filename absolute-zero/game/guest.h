#ifndef AZ_GUEST_H
#define AZ_GUEST_H
/* MKMSZ as a guest of Byward: what the game's side of a machine consists of.
 * Private to this folder and to the checks that look inside a stage. */
#include "extension.h"
#include "pulse.h"
#include "sound.h"
#include <byward/lift.h>
#include <byward/machine.h>

/* Places where the frame loop hands over to the host: a finished frame, the
 * wait for the next retrace, and the request to run the front end. */
enum { FRAME = 0x12f70, FRAME_SKIPPED = 0x142cc, SPIN = 0x14280, TITLE = 0x144e8 };
enum { TEMPLE_BANK = 0xa0 };

/* What services change, and what paired runs restore and compare. */
typedef struct {
    StageState state;
    Word file_address[256];
    Word sound_seed[3];
    Word pad;
    bool live, armed;
    /* The sounds of live play as the driver would know them, without a
     * synthesizer. It points only into the stage's own bank. */
    WessSequencer sounds;
} Hosted;

struct Stage {
    Machine machine; /* first, see stage_of */
    const uint8_t *rom;   /* what the game loads from */
    const uint8_t *clean; /* the owner's image */
    const Extension *extension;
    SoundSink sink;
    void *context;
    WessBank bank; /* live play only */
    StageMode mode;
    CampaignSave *save;
    Word restore_slot;
    Pulse pulse; /* the host's, not part of the machine */
    bool loop; /* the recovered frame loop owns a host stack */
    Hosted host; /* last: the extension's state follows it */
    max_align_t extra[];
};
static inline Stage *stage_of(Machine *s)
{
    return (Stage *)(void *)s;
}

extern const MachineHost mkmsz_host;
/* The typed bridge (bridge.c): hook values from BRIDGE_HOOK up. An
 * extension's own places have EXTENSION_HOOK plus the overlay's place in
 * extension_banks (stage.c). */
enum { SERVICE_HOOK = 1, BRIDGE_HOOK = 2, EXTENSION_HOOK = 128 };
void bridge_bind(Machine *s);
Word bridge_entry(unsigned index); /* 0 past the last one */
bool bridge_call(Machine *s, unsigned id);
bool bridge_claims(unsigned hook, unsigned bank);
bool sound_service(Machine *s, Word pc, Word *value);
bool sound_open(Stage *stage, size_t size);
/* Let the driver run for the step that ends. */
void sound_step(Stage *stage);
#endif
