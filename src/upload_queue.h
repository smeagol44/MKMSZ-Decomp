#ifndef MKMSZ_UPLOAD_QUEUE_H
#define MKMSZ_UPLOAD_QUEUE_H

enum { TEXTURE_POOL_FIRST = 0x200, TEXTURE_POOL_END = 0x300 };
enum { TEXTURE_STACK = 0, TEXTURE_FIXED_4BPP = 1, TEXTURE_FIXED_8BPP = 2 };
enum { TEXTURE_FORMAT_MASK = 0x180, TEXTURE_8BPP = 0x80 };

/* A reusable slot can hold an image smaller than its backing capacity.
 * texture_acquire does not refresh draw_w or draw_h when reusing a slot. */
typedef struct { short storage, busy; } TextureSlot;
typedef struct {
    short flags, field2, width, height, draw_w, draw_h;
    TextureSlot slot;
} Texture;

enum { UPLOAD_TEXTURE = 1, UPLOAD_PALETTE = 2, UPLOAD_SUPERSEDED = 3 };
typedef struct {
    unsigned char *source;
    int kind, slot;
    int count;    /* Texture width in pixels or number of palette entries. */
    int height;   /* Texture rows. Ignored by the palette path. */
} Upload;

typedef char check_texture[sizeof(Texture) == 0x10 ? 1 : -1];
typedef char check_upload[sizeof(Upload) == 0x14 ? 1 : -1];
extern Upload upload_queue[];
extern int upload_index;
extern Texture textures[];
extern unsigned int texture_ptr[], field_802E73E0[];

void queue_image_upload(int kind, unsigned char *source, int slot, int count, int height);
void drain_image_uploads(int single);

#endif
