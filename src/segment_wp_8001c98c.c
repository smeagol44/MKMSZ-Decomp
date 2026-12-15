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
extern u32 field_802E73E0[];
void func_8001C98C(void)
{
    int i;
    func_8001CA38();
    for (i = 0; i < 0x48C; i++) {
        textures[i].flags = -1;
        textures[i].slot.busy = 0;
        textures[i].slot.storage = 0;
    }
    for (i = 0; i < 0x240; i++) {
        field_80290A00[i].active = -1;
        palette_sizes[i] = 0;
        field_802E73E0[i] = 0;
    }
    texture_mode = 1;
}
