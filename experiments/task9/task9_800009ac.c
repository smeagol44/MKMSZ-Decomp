/* Trial only: observed word accesses; record names describe offsets. */
typedef struct {
    int field0;
    int field4;
    int field8;
    int fieldC;
    int field10;
} Record20;

extern volatile int D_80291C00;
extern int D_802C19D0, D_802C18F0, D_8010BD0C;
extern Record20 field_802C1B38[];
extern void func_800011C4(void);

void func_800009AC(void)
{
    int read_index = D_80291C00;
    int count = D_802C19D0;
    int write_index = D_80291C00;
    int now = D_802C18F0;
    int before = field_802C1B38[read_index].field0;
    int saved_index = D_80291C00;
    D_802C19D0 = count + 1;
    D_8010BD0C = saved_index;
    D_80291C00 = -1;
    field_802C1B38[write_index].field8 = now - before;
    func_800011C4();
}
