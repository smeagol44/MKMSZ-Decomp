typedef unsigned int u32;
typedef unsigned char byte;
extern u32 texture_top, resource_floor;
extern byte D_8034B000[];
extern byte D_80400000[];
/* Fixed images and palettes grow upward. Stack textures grow down
 * from the exclusive end of the 4 MiB memory range. */
void reset_image_arena(void)
{
    resource_floor = (u32)D_8034B000;
    texture_top = (u32)D_80400000;
}
