#include "thread_setup.h"
extern void bootstrap_video_and_pi(void *), osInitialize(void);
extern Thread field_800B43C8;
extern unsigned char initial_frame_1[16];
typedef struct ViMode ViMode;
extern ViMode osViModeTable, field_800A86B0, field_800A8B10, *field_8010BD04;
extern Thread field_800B46F8;
extern unsigned char initial_frame_2[16], field_800B6030[];
extern void *field_800B58B0[];
extern int D_80000300, frame_loop_enabled;
extern void start_pi_worker_and_init(void *), osCreateViManager(int), osViSetMode(ViMode *);
extern void osViBlack(int), osCreatePiManager(int, void *, void **, int);

void start_bootstrap_thread(void)
{
    osInitialize();
    osCreateThread(&field_800B43C8, 1, bootstrap_video_and_pi, 0,
                  initial_frame_1 + sizeof(initial_frame_1), 0);
    osStartThread(&field_800B43C8);
}

void bootstrap_video_and_pi(void *unused)
{
    ViMode *mode;

    osCreateViManager(254);
    if (D_80000300 == 1) mode = &osViModeTable;
    else if (D_80000300 == 2) mode = &field_800A8B10;
    else mode = &field_800A86B0;
    osViSetMode(mode);
    field_8010BD04 = mode;
    frame_loop_enabled = 0;
    osViBlack(1);
    osCreatePiManager(150, field_800B6030, field_800B58B0, 480);
    osCreateThread(&field_800B46F8, 2, start_pi_worker_and_init, 0,
                  initial_frame_2 + sizeof(initial_frame_2), 10);
    osStartThread(&field_800B46F8);
    for (;;) {
    }
}
