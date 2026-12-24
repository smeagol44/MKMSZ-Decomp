#ifndef AZ_EXTRACT_H
#define AZ_EXTRACT_H
/* Character packages from the owner's image of Mortal Kombat Trilogy. The
 * program carries a template for each fighter that it knows: his definitions,
 * which are our own work, and import.json, the places of his pictures, sounds
 * and colors in that image. Nothing of the image itself is in the program,
 * and what this writes stays in the owner's folder. */
#include <byward/soul.h>

typedef struct {
    const char *fighter, *name; /* name: of the file in the package */
    const unsigned char *data;
    size_t size;
} TemplateFile;
extern const TemplateFile template_files[]; /* by fighter; ends with NULL */
extern const TemplateFile starter_files[];  /* for starter.c */

enum { TEMPLATES_MOST = 16 };
/* The fighters' ids in the order of the menu, or NULL. */
const char *extract_id(unsigned index);
/* His name as the menu shows it. */
const char *extract_name(unsigned index);
/* Write folder/id. `donor` has passed donor_check. An older package of that
 * id is replaced once the new one is complete. */
bool extract_character(const uint8_t *donor, unsigned index, const char *folder, char error[SOUL_REASON]);
#endif
