typedef unsigned int u32;
typedef struct { u32 w0, w1; } Gfx;
typedef struct { Gfx *dl; int f4; int f8; int fC; int f10; } Rec20;
typedef struct { u32 addr; u32 f4; } Seg8;
typedef struct {
    u32 type, flags;
    u32 *ucode_boot; u32 ucode_boot_size;
    u32 *ucode; u32 ucode_size;
    u32 *ucode_data; u32 ucode_data_size;
    u32 *dram_stack; u32 dram_stack_size;
    u32 *output_buff; u32 *output_buff_size;
    u32 *data_ptr; u32 data_size;
    u32 *yield_data_ptr; u32 yield_data_size;
} OSTask;
extern Rec20 field_802C1B38[];
extern Seg8 field_80111FE0[];
extern int D_802E7DAC;
extern char D_80098340[];
extern char D_80098270[];
extern OSTask D_8009A548;
extern char D_800A7F60[];

void func_80001228(int index)
{
    Gfx *g = field_802C1B38[index].dl;
    g->w0 = 0xBC000406;
    g->w1 = field_80111FE0[D_802E7DAC].addr - 0x80000000;
    D_8009A548.ucode_boot_size = D_80098340 - D_80098270;
    D_8009A548.data_ptr = (u32 *)field_802C1B38[index].dl;
    D_8009A548.data_size = field_802C1B38[index].f8;
    D_8009A548.output_buff_size = (u32 *)D_800A7F60;
}
