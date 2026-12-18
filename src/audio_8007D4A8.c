#include "audio_dma.h"
#include "audio_frame.h"

typedef struct { unsigned words[2]; } AudioCommand;
extern AudioCommand *field_800BA3E0[];
extern unsigned field_800BA450, field_800BA454, field_800BA45C;
extern int field_800A8004;
/* The end of boot code and the start of audio microcode coincide. */
extern char field_80098340[];
extern char D_80098270[], D_80098340[], field_800A94D0[];
extern unsigned char field_800B3D04[];
extern void func_8007D860(void);
extern int func_8008A500(void *, unsigned);
extern unsigned func_8008A3C0(void);
extern AudioCommand *func_8008910C(AudioCommand *, unsigned *, unsigned, int);

int func_8007D4A8(AudioFrame *frame)
{
    unsigned unusedFrameWord;
    unsigned output;
    AudioCommand *end;
    unsigned count;
    unsigned framePadding[2];

    func_8007D860();
    output = func_8008FAC0(frame->samples);
    if (field_800A7F70) {
        /* The original ignores a full AI FIFO. */
        func_8008A500(field_800A7F70->samples, field_800A7F70->length * 4);
    }
    frame->length = ((field_800BA454 - (func_8008A3C0() >> 2) + field_800A8004) & 0xFFF0) + 16;
    if (frame->length < field_800BA450) frame->length = field_800BA450;
    end = func_8008910C(field_800BA3E0[field_800A7F68], &count, output, frame->length);
    if (count > field_800BA45C) func_80083B7C(field_800B3D04, 0, 0);

    frame->task.type = 2;
    frame->task.flags = 0;
    frame->task.boot = D_80098270;
    frame->task.bootSize = (unsigned)D_80098340 - (unsigned)D_80098270;
    frame->task.ucode = field_80098340;
    frame->task.ucodeData = field_800A94D0;
    frame->task.ucodeDataSize = 0x800;
    frame->task.commands = field_800BA3E0[field_800A7F68];
    frame->task.commandSize = (end - field_800BA3E0[field_800A7F68]) * sizeof(AudioCommand);
    frame->task.stack = 0;
    frame->task.stackSize = 0;
    frame->task.output = 0;
    frame->task.outputSize = 0;
    frame->task.yield = 0;
    frame->task.yieldSize = 0;
    return (int)&frame->task;
}
