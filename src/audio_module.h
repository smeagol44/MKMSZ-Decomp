#include "audio_bank_stream.h"
#include "audio_track_setup.h"

typedef struct {
    unsigned char pad0[14];
    unsigned short count;
    unsigned char encoding, pad11[3];
    unsigned encodedSize, size, field1C;
} ModuleHeader;

extern ModuleHeader field_800BCDE0;
extern SequenceState *field_800BCE00;
extern void *field_800BCE04;
extern int field_800BCE08, field_800BCE0C;
extern AudioStream *field_800BCE18;
extern unsigned field_800BCE1C;
extern int field_800BCE20, field_800A8028;
extern int func_80087FFC(int);
extern void func_80087FA0(int);
extern int func_80088028(void);
extern void func_80088098(void);
extern void func_80083E9C(int);
extern int func_80083BB4(unsigned char, void *, unsigned, void *, unsigned);
extern int func_800880EC(int, int);
extern int func_800887A8(int), func_80088864(int, int);

#define MODULE_ENTRY(index) (((SequenceEntry *)field_800BCE00->table->entries) + (index))
#define ALIGN_EVENT(x) do { (x) += (x) & 1; (x) += (x) & 2; (x) += (x) & 4; } while (0)
