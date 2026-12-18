#include "audio_synth.h"

AudioCommand *func_8008910C(AudioCommand *commands, unsigned *count, unsigned output, int length)
{
    Synth *synth = field_800A8210;
    AudioCommand *next = commands;
    unsigned address = output;
    AudioPlayer *player;
    SynthFilter *filter;
    short offset = 0;
    int frames, usec;

    if (!synth->players) {
        *count = 0;
        return next;
    }
    synth->nextSample = func_80089428(synth, &player);
    while ((int)(synth->nextSample - synth->sample) < length) {
        synth->nextSample &= -16;
        usec = player->callback(player);
        player->sample += func_80089394(synth, usec);
        synth->nextSample = func_80089428(synth, &player);
    }
    synth->nextSample &= -16;
    while (length > 0) {
        frames = synth->frameSize;
        if (length < frames)
            frames = length;
        next->words[0] = 0x07000000;
        next->words[1] = 0;
        filter = synth->output;
        filter->param(filter, 6, (void *)address);
        next = filter->pull(filter, &offset, frames, synth->sample, next + 1);
        address += frames * 4;
        length -= frames;
        synth->sample += frames;
    }
    *count = next - commands;
    func_80089300(synth);
    return next;
}
