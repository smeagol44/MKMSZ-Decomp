#include "actors.h"
typedef struct {
    byte pad[0x30];
    int y;
    byte pad34[0x14];
} BridgeRecord;
typedef struct {
    byte pad[0x2114];
    int field2114;
    byte pad2118[0x8C];
    int field21A4;
    byte pad21A8[0xB4];
    int field225C;
} Field800C2568;
typedef struct {
    byte pad[0xCAC];
    int fieldCAC;
} Field802E729C;
extern BridgeRecord *field_80111FF8;
extern Field800C2568 *field_800C2568;
extern Field802E729C *D_802E729C;
extern void func_80028564(void);
void func_802F1D70(void)
{
    field_80111FF8[678].y += 0xAE;
    field_80111FF8[679].y += 0xAE;
    field_800C2568->field2114 += 0xAE;
    field_800C2568->field21A4 = 0x800;
    field_800C2568->field225C = 0x800;
    D_802E729C->fieldCAC += 0xAE;
    func_80028564();
}
