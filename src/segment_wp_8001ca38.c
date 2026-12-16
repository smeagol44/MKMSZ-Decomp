typedef unsigned int u32;
typedef unsigned char byte;
extern u32 texture_top, resource_floor;
extern byte D_8034B000[];
extern byte D_80400000[];
void func_8001CA38(void)
{
    resource_floor = (u32)D_8034B000;
    texture_top = (u32)D_80400000;
}
