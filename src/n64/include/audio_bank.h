#include "audio_bank_stream.h"
#include "sequence.h"

extern int field_800A7F88;
extern int wess_voice_limit, field_800A8018, field_800A801C, field_800A8020;
extern int wess_marker_count, field_800A8028, field_800A802C;
extern AudioStream *field_800A7F80;
extern SequenceState field_800BA528;
extern SequenceTable field_800BA4E0;
extern SequenceBank field_800BA508;
extern volatile unsigned wess_elapsed;
extern void wess_report_bank_error(int);
extern void wess_close_stream_stub(int);

#define ALIGN_WORD(value) do { (value) += (value) & 1; (value) += (value) & 2; } while (0)
