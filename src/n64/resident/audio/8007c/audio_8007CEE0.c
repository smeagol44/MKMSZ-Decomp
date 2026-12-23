#include "audio_config.h"
#include "audio_frame.h"

extern unsigned field_800BA450, field_800BA454, field_800BA458, field_800BA45C;
extern int field_800A7FF8, field_800A7FFC, field_800A800C;
extern int field_800A8004;
extern unsigned char *field_800BA464;
extern AudioBlock *field_800BA44C;
extern IoMesg *field_800BA480;
extern void **field_800BA484;
extern unsigned char field_800BA3F4[];
extern int audio_arena_allocate(int, int, void *, int, int);
extern void fill_bytes(unsigned char *, unsigned char, unsigned);
extern void message_queue_init(Queue *, void **, int);
extern void synth_install(void *, SynthConfig *);

#define ALLOCATE(type, bytes) ((type *)audio_arena_allocate(0, 0, synth->heap, 1, (bytes)))
#define CLEAR(ptr, bytes) fill_bytes((unsigned char *)(ptr), 0, (bytes))

void audio_allocate_buffers(SynthConfig *synth, AudioConfig *config)
{
    float samples;
    unsigned i;

    samples = synth->outputRate / config->rate;
    field_800BA454 = samples;
    if (field_800BA454 < samples) field_800BA454++;
    if (field_800BA454 & 15) field_800BA454 = (field_800BA454 & ~15) + 16;
    field_800BA450 = field_800BA454 - 16;
    field_800BA458 = (int)field_800BA454 + (unsigned)field_800A8004 + 16;

    field_800BA460 = ALLOCATE(SynthVoice, field_800A800C * sizeof(SynthVoice));
    CLEAR(field_800BA460, field_800A800C * sizeof(SynthVoice));
    field_800BA464 = ALLOCATE(unsigned char, field_800A800C);
    CLEAR(field_800BA464, field_800A800C);
    field_800BA44C = ALLOCATE(AudioBlock, field_800A7FF8 * sizeof(AudioBlock));
    CLEAR(field_800BA44C, field_800A7FF8 * sizeof(AudioBlock));
    field_800BA44C->prev = 0;
    field_800BA44C->next = 0;
    for (i = 0; i < field_800A7FF8 - 1; i++) {
        audio_insert_after(&field_800BA44C[i + 1], &field_800BA44C[i]);
        field_800BA44C[i].data = ALLOCATE(unsigned char, field_800A8000);
        CLEAR(field_800BA44C[i].data, field_800A8000);
    }
    field_800BA44C[i].data = ALLOCATE(unsigned char, field_800A8000);
    CLEAR(field_800BA44C[i].data, field_800A8000);

    for (i = 0; i < 2; i++) {
        field_800BA3E0.commands[i] = ALLOCATE(AudioCommand, config->frameSize * sizeof(AudioCommand));
        CLEAR(field_800BA3E0.commands[i], config->frameSize * sizeof(AudioCommand));
    }
    field_800BA45C = config->frameSize;
    for (i = 0; i < 3; i++) {
        field_800BA3E0.frames[i] = ALLOCATE(AudioFrame, sizeof(AudioFrame));
        CLEAR(field_800BA3E0.frames[i], sizeof(AudioFrame));
        field_800BA3E0.frames[i]->samples = ALLOCATE(unsigned char, field_800BA458 * 4);
        CLEAR(field_800BA3E0.frames[i]->samples, field_800BA458 * 4);
    }
    field_800BA480 = ALLOCATE(IoMesg, field_800A7FFC * sizeof(IoMesg));
    CLEAR(field_800BA480, field_800A7FFC * sizeof(IoMesg));
    field_800BA484 = ALLOCATE(void *, field_800A7FFC * sizeof(void *));
    CLEAR(field_800BA484, field_800A7FFC * sizeof(void *));
    message_queue_init(&field_800BA468, field_800BA484, field_800A7FFC);
    synth_install(field_800BA3F4, synth);
}
