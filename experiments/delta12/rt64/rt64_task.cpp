// Run one N64 graphics task through RT64 and save the native framebuffer.
//
// Inputs come from experiments/delta12/frame (rdram.bin in the word-swapped
// layout, task.txt with the 16 OSTask words). RT64 identifies the microcode
// from the ucode text and data in RDRAM, interprets the display list in HLE
// mode, renders with Vulkan into an X11 window and, with "render to RAM"
// on (its default), writes the native-resolution color image back to RDRAM.
//
//   [RT64_NO_NOISE=1] rt64_task rdram.bin task.txt out_dir [frames]
//
// Writes out_dir/rt64_fb.rgba5551 (the 320x240 color image as console
// bytes) and prints identification, timing and command warnings.
#include "hle/rt64_application.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

// RT64 brings in Xlib (and its None macro) through plume on Linux.
#include <X11/Xlib.h>

namespace {
constexpr uint32_t RDRAM_SIZE = 8 * 1024 * 1024;
uint8_t RDRAM[RDRAM_SIZE];
uint8_t DMEM[0x1000], IMEM[0x1000], HEADER[0x40];
uint32_t MI_INTR, DPC_START, DPC_END, DPC_CURRENT, DPC_STATUS, DPC_CLOCK, DPC_BUFBUSY,
    DPC_PIPEBUSY, DPC_TMEM;
uint32_t VI_STATUS, VI_ORIGIN, VI_WIDTH, VI_INTR, VI_V_CURRENT, VI_TIMING, VI_V_SYNC, VI_H_SYNC,
    VI_LEAP, VI_H_START, VI_V_START, VI_V_BURST, VI_X_SCALE, VI_Y_SCALE;
int interrupts = 0;
void checkInterrupts() { interrupts++; }

std::vector<uint32_t> readTask(const char *path) {
    std::vector<uint32_t> words;
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) words.push_back(std::stoul(line, nullptr, 16));
    return words;
}
}  // namespace

int main(int argc, char **argv) {
    if (argc < 4) {
        fprintf(stderr, "usage: %s rdram.bin task.txt out_dir [frames]\n", argv[0]);
        return 2;
    }
    const int frames = (argc > 4) ? atoi(argv[4]) : 1;
    FILE *f = fopen(argv[1], "rb");
    if (!f || fread(RDRAM, 1, 0x400000, f) != 0x400000) { fprintf(stderr, "bad rdram\n"); return 2; }
    fclose(f);
    const std::vector<uint32_t> task = readTask(argv[2]);
    if (task.size() != 16) { fprintf(stderr, "bad task\n"); return 2; }
    const std::string out = argv[3];

    Display *display = XOpenDisplay(nullptr);
    if (!display) { fprintf(stderr, "no X display\n"); return 3; }
    Window window = XCreateSimpleWindow(display, DefaultRootWindow(display), 0, 0, 640, 480, 0, 0, 0);
    XMapWindow(display, window);
    XFlush(display);

    // NTSC 320x240 16-bit, the mode the game's static list targets.
    VI_STATUS = 0x0000320E;
    VI_ORIGIN = (task[12] == 0) ? 0 : 0x300000;
    VI_WIDTH = 320;
    VI_V_SYNC = 0x20D;
    VI_H_SYNC = 0xC15;
    VI_LEAP = 0x0C150C15;
    VI_H_START = 0x006C02EC;
    VI_V_START = 0x002501FF;
    VI_V_BURST = 0x000E0204;
    VI_TIMING = 0x03E52239;
    VI_X_SCALE = 0x200;
    VI_Y_SCALE = 0x400;

    RT64::Application::Core core{};
    core.window = { display, window };
    core.HEADER = HEADER;
    core.RDRAM = RDRAM;
    core.DMEM = DMEM;
    core.IMEM = IMEM;
    core.MI_INTR_REG = &MI_INTR;
    core.DPC_START_REG = &DPC_START;
    core.DPC_END_REG = &DPC_END;
    core.DPC_CURRENT_REG = &DPC_CURRENT;
    core.DPC_STATUS_REG = &DPC_STATUS;
    core.DPC_CLOCK_REG = &DPC_CLOCK;
    core.DPC_BUFBUSY_REG = &DPC_BUFBUSY;
    core.DPC_PIPEBUSY_REG = &DPC_PIPEBUSY;
    core.DPC_TMEM_REG = &DPC_TMEM;
    core.VI_STATUS_REG = &VI_STATUS;
    core.VI_ORIGIN_REG = &VI_ORIGIN;
    core.VI_WIDTH_REG = &VI_WIDTH;
    core.VI_INTR_REG = &VI_INTR;
    core.VI_V_CURRENT_LINE_REG = &VI_V_CURRENT;
    core.VI_TIMING_REG = &VI_TIMING;
    core.VI_V_SYNC_REG = &VI_V_SYNC;
    core.VI_H_SYNC_REG = &VI_H_SYNC;
    core.VI_LEAP_REG = &VI_LEAP;
    core.VI_H_START_REG = &VI_H_START;
    core.VI_V_START_REG = &VI_V_START;
    core.VI_V_BURST_REG = &VI_V_BURST;
    core.VI_X_SCALE_REG = &VI_X_SCALE;
    core.VI_Y_SCALE_REG = &VI_Y_SCALE;
    core.checkInterrupts = checkInterrupts;

    RT64::ApplicationConfiguration appConfig;
    appConfig.useConfigurationFile = false;
    appConfig.detectDataPath = false;
    appConfig.dataPath = out;
    auto app = std::make_unique<RT64::Application>(core, appConfig);
    // RT64 approximates the RDP's dither with noise after blending (on by
    // default). RT64_NO_NOISE=1 turns that off to isolate other differences.
    if (getenv("RT64_NO_NOISE")) app->emulatorConfig.dither.postBlendNoise = false;
    const auto setup = app->setup(0);
    if (setup != RT64::Application::SetupResult::Success) {
        fprintf(stderr, "setup failed: %d\n", int(setup));
        return 4;
    }

    // Keep the console copy pristine so every frame starts from the same input.
    std::vector<uint8_t> pristine(RDRAM, RDRAM + 0x400000);
    double first = 0, total = 0;
    for (int i = 0; i < frames; i++) {
        memcpy(RDRAM, pristine.data(), 0x400000);
        auto t0 = std::chrono::steady_clock::now();
        app->interpreter->loadUCodeGBI(task[4] & 0x3FFFFF, task[6] & 0x3FFFFF, true);
        app->processDisplayLists(RDRAM, task[12] & 0x3FFFFF, 0, true);
        app->updateScreen();
        auto t1 = std::chrono::steady_clock::now();
        double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        if (i == 0) first = ms; else total += ms;
    }
    // Give the render-to-RAM copy time to land, then flush with an empty update.
    for (int i = 0; i < 4; i++) app->updateScreen();

    const RT64::GBI *gbi = app->interpreter->hleGBI;
    static const char *const ucodes[] = { "Unknown", "RDP", "F3D", "F3DGOLDEN", "F3DPD", "F3DWAVE",
        "F3DEX", "F3DEX2", "F3DZEX2", "S2DEX", "S2DEX2", "L3DEX2" };
    if (gbi) printf("gbi %s LowP=%d NoN=%d ReJ=%d\n", ucodes[uint32_t(gbi->ucode)], gbi->flags.LowP,
                    gbi->flags.NoN, gbi->flags.ReJ);
    else printf("gbi none\n");
    printf("api %d\n", int(app->chosenGraphicsAPI));
    printf("interrupts %d\n", interrupts);
    printf("first_frame_ms %.3f\n", first);
    if (frames > 1) printf("mean_frame_ms %.3f over %d\n", total / (frames - 1), frames - 1);

    std::ofstream fb(out + "/rt64_fb.rgba5551", std::ios::binary);
    for (uint32_t i = 0; i < 320 * 240 * 2; i++) fb.put(char(RDRAM[(0x300000 + i) ^ 3]));
    app->end();
    return 0;
}
