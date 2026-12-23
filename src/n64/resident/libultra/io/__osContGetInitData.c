#include "pad_pif.h"

void __osContGetInitData(PadByte *present, PadQuery *ports)
{
    int i;
    PadByte mask = 0;
    PadStatus *cursor = __osContPifRam.queries;
    PadStatus reply;

    /* The boot and channel-selection stores cap the count at four. */
    for (i = 0; i < __osMaxControllers; i++, cursor++, ports++) {
        reply = *cursor;
        ports->error = (reply.incoming & 0xC0) >> 4;
        if (!ports->error) {
            ports->type = (reply.high << 8) | reply.low;
            ports->status = reply.status;
            mask |= 1U << i;
        }
    }
    *present = mask;
}
