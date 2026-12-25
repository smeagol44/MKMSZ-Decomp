#ifndef ABSOLUTE_ZERO_MERGE_H
#define ABSOLUTE_ZERO_MERGE_H
/* A newer import of a character that his owner changed: every file that he
 * didn't touch is the new one, and his own stay. */
#include <byward/soul.h>

/* Whether it can be told which of its files are his. */
bool merge_known(const SoulPackage *old);
/* His files from `old` into the new package's folder `made`. A definition of
 * his gets the entries that only the new one has. `his` counts his files.
 * False: `made` is of no use, and the reason is in `error`. */
bool merge_changes(const SoulPackage *old, const char *made, unsigned *his, char error[SOUL_REASON]);
/* What a file of a fighter is in earlier_files.inc. */
uint64_t merge_number(const char *id, const char *name, const void *data, size_t size);
/* The record of an import: a name and a number for each file but `but`, for the next time. It is
 * text; free() it. NULL without memory. */
char *merge_record(const SoulPackage *package, const char *but, uint64_t digest);
#endif
