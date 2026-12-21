#ifndef MKMSZ_TEXTURE_TABLE_H
#define MKMSZ_TEXTURE_TABLE_H

/* The package and frame readers agree on these offsets. The permanent table tests
 * bit 31 for packed pixels, while the frame-group walk tests nonzero. */
typedef struct Img {
    unsigned int flags;
    short width, height, slot, fieldA;
} TextureHeader;
typedef char check_texture_header[sizeof(TextureHeader) == 12 ? 1 : -1];

/* Only 80002DC8 calls these four wrappers. Preserve the three extra
 * words it supplies even though the wrappers do not forward them. */
void install_texture_8bpp(int source, int width, short height, short slot, int low, int mid, int high);
void install_texture_4bpp(int source, int width, short height, short slot, int low, int mid, int high);
void reserve_texture_8bpp(short width, short height, short slot, int extra0, int extra1, int extra2);
void reserve_texture_4bpp(int width, short height, short slot, int extra0, int extra1, int extra2);

#endif
