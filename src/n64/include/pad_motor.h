#ifndef MKMSZ_PAD_MOTOR_H
#define MKMSZ_PAD_MOTOR_H
#include "pad_device.h"

typedef struct {
    PadByte lead, outgoing, incoming, command;
    unsigned short address;
    PadByte bytes[32], crc;
} PulsePacket;

typedef char check_pulse_packet_size[sizeof(PulsePacket) == 40 ? 1 : -1];

extern PadPif pad_response;
extern PadPif pad_stop_commands[4], pad_start_commands[4];
extern PadByte pad_start_bytes[32], pad_stop_bytes[32];
extern PadDevice field_802C1888;

extern int osMotorStop(PadDevice *device);
extern int osMotorStart(PadDevice *device);
extern int osMotorInit(Queue *queue, PadDevice *device, int channel);
#endif
