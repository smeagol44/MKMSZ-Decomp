#ifndef AZ_POSES_H
#define AZ_POSES_H
/* Poses that a fighter never had, made out of those that he has. The Trilogy
 * knows no ropes and no ledges; this game does. A package's poses.json says
 * which poses to make and from what, and the result is ordinary sprites with
 * their origins, to be shown by animations.json and changed by hand like any
 * other. docs/soul-poses.md tells how they come about. */
#include <byward/soul.h>

#define POSES_FILE "poses.json"
/* Makes them all in a package's folder. True as well if it asks for none. */
bool poses_make(const char *folder, char error[SOUL_REASON]);
#endif
