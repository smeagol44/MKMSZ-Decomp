#ifndef AZ_GALLERY_H
#define AZ_GALLERY_H
#include "clip.h"
#include <SDL3/SDL.h>

typedef struct {
    char *path;
    ClipInfo info;
    bool valid;
    SDL_Time modified;
    uint64_t size;
    char date[40];
    Still *still;
    uint64_t key;
} Card;

typedef enum { SHELF, FOLDER, RETURN } GalleryFocus;
typedef enum { BROWSE_CLIPS, ACTIONS, CONFIRM } GalleryDialog;

typedef struct {
    char *folder;
    Card *cards;
    int count, at;
    char key[32], pad[32];
    GalleryFocus focus;
    GalleryDialog dialog;
    int option;
    float slide;
    bool refresh;
    Uint64 next;
    SDL_Time modified;
    struct Scan *scan;
} Gallery;

struct Front;
void gallery_close(Gallery *g);
void gallery_poll(struct Front *f, bool wait);
bool gallery_nav(struct Front *f, int nav);
void gallery_point(struct Front *f, float x, float y, bool click);
#endif
