#ifndef AZ_EXTENSION_H
#define AZ_EXTENSION_H
/* What a module next to the stock game adds to a stage: the Randomizer and
 * imported fighters. Without one, nothing here has any effect. The stage
 * calls these from the simulation thread. */
#include "stage.h"
#include <byward/machine.h>

/* A place where the extension gets the first say, like the host's own
 * services. At the start of a function, returning true replaces the call and
 * false leaves it to the game, natively if it is recovered. Anywhere else the
 * function stays with the interpreter. bank is the overlay that has to be
 * loaded, or 0 for resident code. */
typedef struct {
    Word pc, bank;
} ExtensionHook;
/* An instruction or data word of resident code (bank 0) or of an overlay.
 * `old` has to be there, or the stage doesn't open. */
typedef struct {
    Word address, bank, old, now;
} ExtensionPatch;

typedef struct Extension {
    const void *context; /* read-only while the stage is open */
    /* An image that the game loads from in place of the clean one, or NULL.
     * At least as large; a larger one has room for more files. Functions
     * whose code differs from the clean image are interpreted. */
    const uint8_t *image;
    size_t image_size;
    const ExtensionHook *hooks;
    const ExtensionPatch *patches;
    unsigned hook_count, patch_count;
    /* Plain data that belongs to the run, zeroed at first. It is part of the
     * machine's host state, so it holds no pointers that a call can change. */
    size_t state_size;
    void (*open)(Machine *s);              /* resident code is in memory */
    void (*started)(Machine *s);           /* the first job is scheduled */
    bool (*service)(Machine *s, Word pc);  /* sets v0 itself */
    void (*loaded)(Machine *s, Word file, Word address, Word size);
    uint16_t (*pad)(Machine *s, uint16_t actions); /* before every step */
    void (*stepped)(Machine *s);           /* after every step */
    uint32_t sound_module; /* optional relocated SN64 bank in the session image */
} Extension;

const Extension *stage_extension(const Machine *s);
void *stage_extra(Machine *s);

/* campaign_play with an extension, which the caller keeps. */
Stage *campaign_extend(const uint8_t *rom, size_t size, unsigned number, unsigned retry, unsigned difficulty,
                       CampaignSave *save, bool resume, const Extension *extension);
/* Calls into the game for services and between steps. */
Word stage_call(Machine *s, Word entry, Word a0, Word a1, Word a2, Word a3);
/* From between steps only: on the host's own stack. */
Word stage_call_idle(Machine *s, Word entry, Word a0, Word a1);
#endif
