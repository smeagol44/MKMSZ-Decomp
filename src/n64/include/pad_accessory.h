#ifndef MKMSZ_PAD_ACCESSORY_H
#define MKMSZ_PAD_ACCESSORY_H

struct PadDevice;
extern int pad_probe_accessory(void);
extern int pad_check_pak(void *state);
extern int pad_initialize_pulse_device(struct PadDevice *state);

#endif
