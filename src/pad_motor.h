#ifndef MKMSZ_PAD_MOTOR_H
#define MKMSZ_PAD_MOTOR_H
#include "pad_pif.h"

/* Prefix view through byte 0x65 only. The allocation extent is unknown. */
typedef struct PadDevice {
    int state;
    Queue *queue;
    int channel;
    PadByte unknown[0x65 - 12], bank;
} PadDevice;

typedef struct {
    PadByte lead, outgoing, incoming, command;
    unsigned short address;
    PadByte bytes[32], crc;
} PulsePacket;

typedef char check_pulse_packet_size[sizeof(PulsePacket) == 40 ? 1 : -1];

extern PadByte pad_response[64];
extern PadPif pad_stop_commands[4], pad_start_commands[4];
extern PadByte pad_start_bytes[32], pad_stop_bytes[32];
extern PadDevice field_802C1888;

extern int pad_stop_pulse(PadDevice *device);
extern int pad_start_pulse(PadDevice *device);
extern int pad_prepare_pulses(Queue *queue, PadDevice *device, int channel);
#endif
