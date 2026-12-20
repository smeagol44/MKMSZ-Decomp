#include "audio_decode.h"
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
extern int wess_in_event_range(int);
extern void wess_report_event_error(int);
extern int wess_acquire_event_stream(void);
extern void wess_release_event_stream(void);
extern void wess_close_stream_stub(int);
extern int wess_read_event(int, int);
extern int wess_measure_event(int), wess_load_event(int, int);
extern int wess_forget_event(int);

#define MODULE_ENTRY(index) (field_800BCE00->table->entries + (index))
#define ALIGN_EVENT(x) do { (x) += (x) & 1; (x) += (x) & 2; (x) += (x) & 4; } while (0)
