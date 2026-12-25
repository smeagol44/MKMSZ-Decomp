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

enum { TEMPLATES_MOST = 40 };
/* The fighters' ids in the order of the menu, or NULL. */
const char *extract_id(unsigned index);
/* His name as the menu shows it. */
const char *extract_name(unsigned index);
/* The fighter of this id, or -1. */
int extract_find(const char *id);
/* The "revision" of the packages that this version writes. An older version's
 * have a lower one: raise it in the template when what comes out changes. */
int extract_revision(unsigned index);
/* What a package tells of its origin: {"from": "mkt", "digest": the
 * soul_digest of everything else as the import left it, "files": a number for
 * each file, by which merge.c finds those that were changed since}. */
#define EXTRACT_RECORD "imported.json"
/* Write a complete package next to those in `folder`, under a name that no
 * list shows. `donor` has passed donor_check. The caller moves it. */
enum { EXTRACT_PATH = 1200 };
bool extract_aside(const uint8_t *donor, unsigned index, const char *folder, char made[EXTRACT_PATH], char error[SOUL_REASON]);
/* Write folder/id. A package there is replaced once the new one is complete. */
bool extract_character(const uint8_t *donor, unsigned index, const char *folder, char error[SOUL_REASON]);
#endif
