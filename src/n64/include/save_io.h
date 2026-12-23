#ifndef SAVE_IO_H
#define SAVE_IO_H

#include "pad_accessory.h"
#include "actors.h"
#include "save_buffer.h"

extern int D_800A0314;
extern byte controller_pak[], D_800A0300[], D_800A0310[];
extern int pad_find_save_note(void *, u16, u32, byte *, byte *, int *);
extern int pad_allocate_save_note(void *, u16, u32, byte *, byte *, int *);
extern int pak_read_save_image(void *, int *, void *);
extern int pak_write_save_image(void *, int *, void *);
extern u32 save_checksum(u32 *);
extern void save_initialize_buffer(u32 *);

#endif
