#ifndef MKMSZ_PAD_MOTOR_H
#define MKMSZ_PAD_MOTOR_H
#include "pad_device.h"

typedef struct {
    PadByte lead, outgoing, incoming, command;
    unsigned short address;
    PadByte bytes[32], crc;
} PulsePacket;

typedef char check_pulse_packet_size[sizeof(PulsePacket) == 40 ? 1 : -1];

extern PadPif __osPfsPifRam;
extern PadPif _MotorStopData[4], _MotorStartData[4];
extern PadByte _motorstartbuf[32], _motorstopbuf[32];
extern PadDevice field_802C1888;

extern int osMotorStop(PadDevice *device);
extern int osMotorStart(PadDevice *device);
extern int osMotorInit(Queue *queue, PadDevice *device, int channel);
#endif
