#ifndef AZ_RESOURCES_H
#define AZ_RESOURCES_H
#include <stdbool.h>
#include <stdint.h>

typedef enum { MYTHOLOGIES, TRILOGY } ResourceSet;

/* All returned storage belongs to the caller (SDL_free). A source must
 * match the complete original digest. A cache must match its own digest. */
uint8_t *resources_load(const char *path, ResourceSet set);
char *resources_find(const char *folder, ResourceSet set);
char *resources_install(const char *folder, ResourceSet set, const char *source);
#endif
