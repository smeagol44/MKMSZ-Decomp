#ifndef MKMSZ_INPUT_HISTORY_H
#define MKMSZ_INPUT_HISTORY_H

#include "actors.h"

extern void input_handle_button_event(u16 id, void *history, u16 side, u16 mode);
extern void input_require_active_side(int value, int side, int mode, int id);

#endif
