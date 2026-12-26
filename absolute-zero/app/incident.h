#ifndef AZ_INCIDENT_H
#define AZ_INCIDENT_H
#include "stage.h"

/* Inputs have already gone through the controls, the 30 Hz clock and story
 * page handling. No SDL events or menu keystrokes are recorded. */
typedef struct {
    enum { PLAY_STOCK, PLAY_STORY, PLAY_RANDOMIZER, PLAY_NETWORK, PLAY_PRACTICE, PLAY_TRAINING } mode;
    unsigned stage, retry, difficulty;
    bool resume;
    int fighter, rival; /* 0 stock, -1 custom, otherwise extract_id index + 1 */
} PlayStart;

typedef struct History History;
History *history_open(PlayStart start);
void history_reset(History *history);
void history_input(History *history, Stage *stage, uint16_t pad, uint32_t digest);
void history_error(History *history, Stage *stage, const char *phase);
void history_close(History *history);

#endif
