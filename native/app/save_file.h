#ifndef AURORA_SAVE_FILE_H
#define AURORA_SAVE_FILE_H
#include "stage.h"

/* directory ends in a separator, as returned by SDL_GetPrefPath.
 * Keep the returned path until the last commit, then SDL_free it. */
char *open_save_file(CampaignSave *save, const char *directory);
#endif
