#include "audio_dma.h"
#include "audio_frame.h"

extern unsigned field_800BA450, field_800BA454, field_800BA45C;
extern int field_800A8004;
/* The end of boot code and the start of audio microcode coincide. */
extern char field_80098340[];
extern char D_80098270[], D_80098340[], field_800A94D0[];
extern unsigned char field_800B3D04[];
extern void audio_recycle_dma(void);
extern int osAiSetNextBuffer(void *, unsigned);
extern unsigned osAiGetLength(void);
extern AudioCommand *alAudioFrame(AudioCommand *, unsigned *, unsigned, int);

int audio_build_task(AudioFrame *frame)
{
    unsigned unusedFrameWord;
    unsigned output;
    AudioCommand *end;
    unsigned count;
    unsigned framePadding[2];

    audio_recycle_dma();
    output = osVirtualToPhysical(frame->samples);
    if (field_800A7F70) {
        /* The original ignores a full AI FIFO. */
        osAiSetNextBuffer(field_800A7F70->samples, field_800A7F70->length * 4);
    }
    /* AI reports bytes remaining. Each PCM frame uses four bytes. */
    frame->length = ((field_800BA454 - (osAiGetLength() >> 2) + field_800A8004) & 0xFFF0) + 16;
    if (frame->length < field_800BA450) frame->length = field_800BA450;
    end = alAudioFrame(field_800BA3E0.commands[field_800A7F68], &count, output, frame->length);
    if (count > field_800BA45C) audio_report_diagnostic(field_800B3D04, 0, 0);

    frame->task.type = 2;
    frame->task.flags = 0;
    frame->task.boot = D_80098270;
    frame->task.bootSize = (unsigned)D_80098340 - (unsigned)D_80098270;
    frame->task.ucode = field_80098340;
    frame->task.ucodeData = field_800A94D0;
    frame->task.ucodeDataSize = 0x800;
    frame->task.commands = field_800BA3E0.commands[field_800A7F68];
    frame->task.commandSize = (end - field_800BA3E0.commands[field_800A7F68]) * sizeof(AudioCommand);
    frame->task.stack = 0;
    frame->task.stackSize = 0;
    frame->task.output = 0;
    frame->task.outputSize = 0;
    frame->task.yield = 0;
    frame->task.yieldSize = 0;
    return (int)&frame->task;
}
