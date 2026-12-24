#ifndef AURORA_SAVE_FILE_H
#define AURORA_SAVE_FILE_H
#include "stage.h"

/* directory ends in a separator, as returned by SDL_GetPrefPath.
 * Keep the returned path until the last commit, then SDL_free it. */
char *open_save_file(CampaignSave *save, const char *directory);
/* Stage name of the newest saved game, or NULL if there is nothing to
 * continue. The game itself still checks the record when it loads. */
const char *saved_stage(const char *folder);
#endif
