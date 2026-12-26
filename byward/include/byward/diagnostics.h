#ifndef BYWARD_DIAGNOSTICS_H
#define BYWARD_DIAGNOSTICS_H

#include <stdbool.h>
#include <stddef.h>

/* One desktop application, one producer (the main thread). Optional, no
 * dependency on a window. Folder as for SDL_GetPrefPath. Only supply fixed
 * labels, build metadata and numeric simulation facts. Never pass raw error
 * messages, paths, player text, network data, process memory or device IDs.
 * Snapshot arguments are copied synchronously. */
bool diagnostics_open(const char *folder, const char *build);
bool diagnostics_active(void);
void diagnostics_event(const char *format, ...);
void diagnostics_snapshot(const char *facts, const char *history, size_t length);
bool diagnostics_failure(const char *operation);
bool diagnostics_export(void);
const char *diagnostics_directory(void);
void diagnostics_close(void);

#endif
