#include "event_region.h"

/* D_802E729C is the Bridge linker alias for field_802E729C. */
typedef struct {
    unsigned char pad0[0x13C];
    int field13C;
    unsigned char pad140[0x64];
    int field1A4;
    unsigned char pad1A8[0xB04];
    int fieldCAC;
} BridgeState;

extern BridgeState *D_802E729C;
