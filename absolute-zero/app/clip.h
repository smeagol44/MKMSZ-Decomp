#ifndef AZ_CLIP_H
#define AZ_CLIP_H

#include "incident.h"
#include "run.h"
#include "preview.h"
#include <byward/soul.h>

/* A clip always starts at a reproducible game entry. The prefix is only
 * inputs and logical events. The view is the last 450 simulation ticks. */
enum { CLIP_WINDOW = 450, VERSUS_V6 = 6, VERSUS_V8 = 8, VERSUS_REVISION = ARENA_REVISION };
static inline bool clip_versus(unsigned revision)
{
    return revision == VERSUS_V6 || revision == VERSUS_V8 || revision == VERSUS_REVISION;
}
#define CLIP_SUFFIX ".azclip"
typedef struct {
    char id[SOUL_ID], name[SOUL_ID];
    uint64_t digest;
} ClipActor;

/* A menu transaction takes effect just before its next input sample. */
typedef struct {
    Lesson lesson;
    ClipActor hero, rival;
    bool reset;
    unsigned drop; /* reward + 1, or zero */
} TrainingEdit;

typedef struct {
    ClipActor hero, rival;
    Ruleset versus;
    RunOptions options;
    Progress progress;
    Extras extras; /* all pointers cleared */
    bool donor, map, news;
} ClipRules;

typedef struct {
    PlayStart start;
    unsigned ticks, stage;
    uint32_t simulation;
    int64_t when;
    char version[32];
    uint8_t local, first_kind, second_kind, arena;
    ClipActor hero, rival;
} ClipInfo;

typedef struct {
    unsigned tick;
    InKind kind;
    uint32_t value;
    int place;
    uint8_t checks[sizeof(((Progress *)0)->collected)];
    TrainingEdit edit;
} ClipEvent;

typedef struct Clip {
    ClipInfo info;
    ClipRules rules;
    CampaignSave save; /* data only, no callbacks */
    uint32_t *pad; /* logical samples, P2 in the upper half since simulation 5 */
    ClipEvent *events;
    unsigned count, capacity, space;
    uint32_t check[CLIP_WINDOW];
    bool failed;
} Clip;

bool clip_actor(ClipActor *actor, const SoulEntry *entry);
bool clip_same_actor(const ClipActor *recorded, const ClipActor *installed);
Clip *clip_begin(PlayStart start, const ClipRules *rules, const CampaignSave *save);
void clip_event(void *clip, InKind kind, uint32_t value, int place, const uint8_t *checks);
void clip_training(Clip *c, const TrainingEdit *edit);
void clip_tick(Clip *clip, uint32_t buttons, unsigned stage, uint32_t check);
void clip_free(Clip *clip);
unsigned clip_first(const Clip *clip);
bool clip_info(const char *path, ClipInfo *info);
Clip *clip_load(const char *path);
bool clip_store(const Clip *clip, const char *path);

/* The writer owns a snapshot. The live game can change or end immediately. */
typedef struct ClipWriter ClipWriter;
ClipWriter *clip_write(const Clip *clip, const char *directory, const QueueView *view);
bool clip_finished(ClipWriter *writer, bool wait, bool *ok);
#endif
