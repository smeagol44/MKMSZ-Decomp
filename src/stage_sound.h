#ifndef STAGE_SOUND_H
#define STAGE_SOUND_H
#include "actors.h"
#include "track_flags.h"

/* The same big-endian bytes at +2 are read as a halfword by the
 * attenuation helper and as just the low byte by the constructors. */
typedef struct {
    u16 sequence;
    union {
        u16 word;
        struct { byte field2, level; } bytes;
    } primary;
    u16 levelRange, baseBend, bendRange;
} SoundDescriptor;
typedef char check_sound_descriptor[sizeof(SoundDescriptor) == 10 ? 1 : -1];
extern SoundDescriptor field_800A1730[];

/* Prefix through control 15. A tag update transports eight more bytes,
 * including the tempo and position fields in the IDO TrackParams view. */
typedef struct {
    unsigned flags;
    byte level, pan;
    short patch, pitchBend;
    byte selector, control15;
} SoundTrigger;
enum { SFX_LEVEL_PAN_BEND = TRACK_PARAM_LEVEL | TRACK_PARAM_PAN | TRACK_PARAM_BEND };

/* Keep the previous spelling available to archived experiment sources. */
typedef struct {
    int kind;
    byte field4, field5, pad6[2];
    short field8;
} SoundParams;

typedef union { SoundTrigger trigger; SoundParams params; byte message[20]; } StageSound;
typedef char check_stage_sound[sizeof(SoundTrigger) == 12 && sizeof(StageSound) == 20 ? 1 : -1];
extern StageSound D_802C1188;

extern void sfx_play_tagged(int slot, int tag, int pan, void *record);
extern void sfx_play_at_level(int slot, int tag, int pan, int level);
extern int sfx_descriptor_status(int slot);
extern void sfx_stop_descriptor(int slot);
extern void wess_queue_tag_update(int, void *);
extern void func_80064EC8(int, int, int, SoundParams *);
#endif
