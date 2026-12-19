#ifndef MKMSZ_TEXTURE_TABLE_H
#define MKMSZ_TEXTURE_TABLE_H

/* Only 80002DC8 calls these four wrappers. Preserve the three extra
 * words it supplies even though the wrappers do not forward them. */
void func_8001C058(int source, int width, short height, short slot, int low, int mid, int high);
void func_8001C1FC(int source, int width, short height, short slot, int low, int mid, int high);
void func_8001C0AC(short width, short height, short slot, int extra0, int extra1, int extra2);
void func_8001C250(int width, short height, short slot, int extra0, int extra1, int extra2);

#endif
