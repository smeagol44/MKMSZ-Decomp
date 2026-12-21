#include "thread_setup.h"
extern void bootstrap_video_and_pi(void *), func_8008EE50(void);
extern Thread field_800B43C8;
extern unsigned char initial_frame_1[16];
typedef struct ViMode ViMode;
extern ViMode field_800A8250, field_800A86B0, field_800A8B10, *field_8010BD04;
extern Thread field_800B46F8;
extern unsigned char initial_frame_2[16], field_800B6030[];
extern void *field_800B58B0[];
extern int D_80000300, field_8009A9D0;
extern void start_pi_worker_and_init(void *), func_8008A890(int), func_8008AC20(ViMode *);
extern void func_8008B120(int), func_8008D710(int, void *, void **, int);

void start_bootstrap_thread(void)
{
    func_8008EE50();
    func_8008ECD0(&field_800B43C8, 1, bootstrap_video_and_pi, 0,
                  initial_frame_1 + sizeof(initial_frame_1), 0);
    func_8008F660(&field_800B43C8);
}

void bootstrap_video_and_pi(void *unused)
{
    ViMode *mode;

    func_8008A890(254);
    if (D_80000300 == 1) mode = &field_800A8250;
    else if (D_80000300 == 2) mode = &field_800A8B10;
    else mode = &field_800A86B0;
    func_8008AC20(mode);
    field_8010BD04 = mode;
    field_8009A9D0 = 0;
    func_8008B120(1);
    func_8008D710(150, field_800B6030, field_800B58B0, 480);
    func_8008ECD0(&field_800B46F8, 2, start_pi_worker_and_init, 0,
                  initial_frame_2 + sizeof(initial_frame_2), 10);
    func_8008F660(&field_800B46F8);
    for (;;) {
    }
}
