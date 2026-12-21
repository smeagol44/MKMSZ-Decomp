#ifndef MKMSZ_PALETTE_SLOTS_H
#define MKMSZ_PALETTE_SLOTS_H

/* CPU handles and draw selectors reach the same records through different
 * linker bases. Subtract PALETTE_BIAS from the handle to index either
 * selector view. The reference cache is a separate table. */
enum {
    PALETTE_BIAS = 0x80,
    PALETTE_DYNAMIC_FIRST = 0x140,
    PALETTE_DYNAMIC_END = 0x240,
    PALETTE_SELECTOR_COUNT = 0x240,
    PALETTE_PRESERVED = 0x200,
    PALETTE_FREE = -1
};

typedef struct {
    short index, active, size, field6;
} PaletteHandle;
typedef struct {
    unsigned char *source;
    short refs, handle;
} PaletteCacheEntry;

typedef char check_palette_handle[sizeof(PaletteHandle) == 8 ? 1 : -1];
typedef char check_palette_cache[sizeof(PaletteCacheEntry) == 8 ? 1 : -1];
extern PaletteHandle handles[], field_80290A00[];
extern unsigned int palette_buffer[];
extern short palette_sizes[];
extern PaletteCacheEntry cache[];

#endif
