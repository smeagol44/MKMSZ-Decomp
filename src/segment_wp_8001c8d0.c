typedef unsigned int u32;
typedef unsigned char byte;
typedef struct { short storage, busy; } TextureSlot;
typedef struct {
    short flags, field2, width, height, draw_w, draw_h;
    TextureSlot slot;
} Texture;
typedef struct { short index, active, size, field6; } Handle;
extern Texture textures[];
extern u32 texture_ptr[], texture_top, resource_floor, texture_mode;
extern Handle handles[];
extern short palette_sizes[];
extern u32 palette_buffer[];
void texture_release(int id);
void func_8001CA38(void);
extern Handle field_80290A00[];
void func_8001C8D0(void)
{
    int i;
    for (i = 0x200; i < 0x300; i++) {
        if (textures[i].slot.storage != 1 && textures[i].slot.storage != 2)
            texture_release(i);
    }
    for (i = 0; i < 0x240; i++) {
        if (field_80290A00[i].size != 0x200)
            field_80290A00[i].active = -1;
        if (palette_sizes[i] != 0x200)
            palette_sizes[i] = 0;
    }
}
