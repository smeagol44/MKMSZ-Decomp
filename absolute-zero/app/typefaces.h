#ifndef AZ_TYPEFACES_H
#define AZ_TYPEFACES_H
#include "letters.h"
#include <byward/renderer.h>

/* The fonts of the menus and of enhanced text, by Typeface. The player can put
 * others in their place: fonts/roman.ttf in the data folder, and so on. */
typedef struct {
    Asset faces[FACE_COUNT];
    void *own[FACE_COUNT]; /* files that were read */
    Lettering *letters;
} Typefaces;

#ifdef __cplusplus
extern "C" {
#endif
/* folder is the data folder, or NULL for the built-in fonts only. */
bool typefaces_open(Typefaces *t, const char *folder);
void typefaces_close(Typefaces *t);
const char *typeface_name(Typeface face);
RendererConfig typefaces_config(const Typefaces *t);
#ifdef __cplusplus
}
#endif
#endif
