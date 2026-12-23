#include "audio_delay.h"

AudioCommand *_filterBuffer(DelayCoefficients *coeff, int address, int frames, AudioCommand *cursor)
{
    AudioCommand *commands = cursor;
    PUT_COMMAND(commands, 0x08000000 | (address & 0xFFFF),
                ((unsigned)(address & 0xFFFF) << 16) | ((frames * 2) & 0xFFFF));
    PUT_COMMAND(commands, 0x0B000020, osVirtualToPhysical(coeff->coefficients));
    PUT_COMMAND(commands, (0x0E000000 | ((coeff->flags & 0xFF) << 16)) | coeff->commandGain,
                osVirtualToPhysical(coeff->state));
    coeff->flags = 0;
    return commands;
}
