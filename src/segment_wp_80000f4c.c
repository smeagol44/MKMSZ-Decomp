typedef unsigned int u32;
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
typedef struct { int id; int flag; } PakSlot;
extern void func_800011F0(void *task);
extern void func_80001228(int index);
extern void func_8008A7E0(void);
extern void *D_8009A53C;
extern void *D_8009A538;
extern OSTask D_8009A548;
extern short D_800BF35E;
extern volatile unsigned short D_800C11E8;
extern volatile int D_800EEC24;
extern volatile int D_8010BD0C;
extern volatile int D_802E7DAC;
extern volatile PakSlot field_80111FE0[];

void func_80000F4C(void)
{
    void *task;
    int i;

    if (D_8009A53C != 0)
        return;
    task = D_8009A538;
    if (task != 0) {
        D_8009A53C = task;
        D_8009A538 = 0;
        if (D_800EEC24 >= 0) {
            D_800C11E8 = 1;
            D_800BF35E = 0;
            func_8008A7E0();
        } else {
            D_800BF35E = 1;
            func_800011F0(task);
        }
        return;
    }
    if (D_800C11E8 != 0) {
        D_800C11E8 = 0;
        func_800011F0(&D_8009A548);
        return;
    }
    if (D_802E7DAC < 0 && D_800EEC24 < 0 && D_8010BD0C >= 0) {
        for (i = 0; i < 2; i++) {
            if (field_80111FE0[i].flag != 0) {
                field_80111FE0[i].flag = 0;
                D_800EEC24 = D_8010BD0C;
                D_802E7DAC = i;
                D_8010BD0C = -1;
                D_8009A548.flags = 0;
                func_80001228(D_800EEC24);
                func_800011F0(&D_8009A548);
                return;
            }
        }
    }
}
