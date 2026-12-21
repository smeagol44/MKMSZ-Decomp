#ifndef MKMSZ_RESOURCE_CALLS_H
#define MKMSZ_RESOURCE_CALLS_H

/* The Fire setup passes a rounded full word for width and a word from
 * the descriptor for count. Some other callers narrow explicitly. */
void init_texture_8bpp(int source, int width, short height, short slot);
void palette_upload(unsigned char *source, int count, short id, short mode);
int file_unpacked_size(int file);

#endif
