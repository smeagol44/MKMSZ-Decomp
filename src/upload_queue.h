#ifndef MKMSZ_UPLOAD_QUEUE_H
#define MKMSZ_UPLOAD_QUEUE_H

typedef struct { short storage, busy; } TextureSlot;
typedef struct {
    short flags, field2, width, height, draw_w, draw_h;
    TextureSlot slot;
} Texture;

typedef struct {
    unsigned char *source;
    int kind, slot, count, field10;
} Upload;

extern Upload upload_queue[];
extern int upload_index;
extern Texture textures[];
extern unsigned int texture_ptr[], field_802E73E0[];

#endif
