#include "pad_device.h"

extern PadPif __osPfsPifRam;
extern void __osPfsRequestData(PadByte command);
extern void __osPfsGetInitData(PadByte *mask, PadQuery *ports);

int __osPfsGetStatus(Queue *queue, int channel)
{
    PadQuery ports[4];
    void *message;
    PadByte mask;
    int result;

    __osPfsRequestData(0);
    __osSiRawStartDma(1, __osPfsPifRam.bytes);
    osRecvMesg(queue, &message, 1);
    result = __osSiRawStartDma(0, __osPfsPifRam.bytes);
    osRecvMesg(queue, &message, 1);
    /* The parser writes the error byte on failure but leaves status
     * untouched. The status pair is tested before that error. */
    __asm__ __volatile__("" : "=m"(ports));
    __osPfsGetInitData(&mask, ports);
    if ((ports[channel].status & 1) && (ports[channel].status & 2))
        return 2;
    if (ports[channel].error || !(ports[channel].status & 1))
        return 1;
    if (ports[channel].status & 4)
        return 4;
    return result;
}
