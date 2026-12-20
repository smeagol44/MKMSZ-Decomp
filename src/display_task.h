#ifndef MKMSZ_DISPLAY_TASK_H
#define MKMSZ_DISPLAY_TASK_H

#include "actors.h"

/* Display-list buffers and VI framebuffers are acquired independently.
 * These constants describe the two resident arrays and their byte strides. */
enum {
    DISPLAY_LIST_SLOTS = 2,
    DISPLAY_LIST_STRIDE = 0x17800,
    FRAMEBUFFER_SLOTS = 2,
    FRAMEBUFFER_STRIDE = 0x25800
};

typedef struct {
    u32 address;
    int available;
} FramebufferSlot;

/* Shared O32 task layout used by the SP dispatcher and the display-list
 * patcher. The boot-code range and output pointer are installed separately. */
typedef struct {
    u32 type, flags;
    u32 *ucode_boot; u32 ucode_boot_size;
    u32 *ucode; u32 ucode_size;
    u32 *ucode_data; u32 ucode_data_size;
    u32 *dram_stack; u32 dram_stack_size;
    u32 *output_buff; u32 *output_buff_size;
    u32 *data_ptr; u32 data_size;
    u32 *yield_data_ptr; u32 yield_data_size;
} OSTask;
extern OSTask D_8009A548;

typedef char check_framebuffer_slot[sizeof(FramebufferSlot) == 8 ? 1 : -1];
/* The task carries pointers whose width follows the target compiler. */
typedef char check_display_task[sizeof(void *) != 4 || sizeof(OSTask) == 0x40 ? 1 : -1];

/* Queue tokens received by thread 4. Their values differ from the OS event
 * numbers used to bind the SP, DP and pre-NMI notifications. */
enum {
    DISPLAY_EVENT_SP = 4,
    DISPLAY_EVENT_DP = 9,
    DISPLAY_EVENT_PRE_NMI = 14
};

enum {
    DISPLAY_MSG_SP_DONE = 1,
    DISPLAY_MSG_DP_SYNC = 2,
    DISPLAY_MSG_FRAME = 3,
    DISPLAY_MSG_SCHEDULE = 4,
    DISPLAY_MSG_PRE_NMI = 5
};

#endif
