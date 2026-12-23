#include "action_calls.h"
#include "pad_pulse.h"
extern int camera_shake_offset, field_8009A92C, camera_shake_level;
extern short field_8009FC14[32];

void camera_shake_process(int level)
{
    /* The actor word holds a tick count for the shake processes. */
    int delay = (int)g_current_controller->actor;
    int cycles = g_current_controller->args[6];
    int i, cycle;
    int vertical, horizontal;

    if (camera_shake_level && camera_shake_level >= level)
        level = 0u - level;
    else
        camera_shake_level = level;
    /* The two pulse widths are min(8, abs(level)) and max(1, 8 - abs(level)). */
    if ((level != 0) & (delay > 0)) {
        if (cycles > 0)
            pad_schedule_pulses(1, (u32)delay * cycles * 16,
                          (level >= 0 ? level > 8 : (int)(0u - level) > 8) ? 8 :
                          (level >= 0 ? (short)level : (short)(0u - level)),
                          (level >= 0 ? 8 - level <= 0 : 8 + level <= 0) ? 1 :
                          (level >= 0 ? 8 - level : 8 + level),
                          0, 0, 1, 1);
    }
    for (cycle = 0; cycle < cycles; cycle++) {
        /* A competing shake can change the active level during each wait. */
        i = 0;
        do {
            if (!camera_shake_level) {
                level = 0u - level;
                camera_shake_level = level;
            } else if (level > 0 && camera_shake_level != level)
                level = 0u - level;
            if (level > 0) {
                vertical = field_8009FC14[i++] * level;
                horizontal = field_8009FC14[i++] * level;
                camera_shake_offset = vertical;
                field_8009A92C = horizontal;
            } else {
                i += 2;
            }
            controller_wait((u16)delay);
        } while (i < 32);
    }
    if (camera_shake_level == level) {
        camera_shake_offset = 0;
        field_8009A92C = 0;
        camera_shake_level = 0;
    }
    controller_exit_current();
}
