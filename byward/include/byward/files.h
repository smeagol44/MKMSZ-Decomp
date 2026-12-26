#ifndef BYWARD_FILES_H
#define BYWARD_FILES_H
#include <stdbool.h>
#include <stddef.h>

/* folder ends in a separator, as SDL_GetPrefPath returns it. To be released
 * with SDL_free. */
char *join_path(const char *folder, const char *name);
/* Replace the file in one step. A failed write leaves the old one alone and
 * the reason in SDL_GetError. */
bool replace_file(const char *path, const void *data, size_t size);
/* Show a local directory in the system file manager. */
bool open_directory(const char *path);
#endif
