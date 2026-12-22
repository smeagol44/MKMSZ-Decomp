// Run one N64 graphics task through libultraship's Fast3D interpreter.
//
// libultraship executes host display lists: 64-bit command words, host
// pointers, host-endian vertices and matrices, and a "segmented" flag in bit
// 0 of an address (ports set it; N64 lists never do). This adapter is the
// work a console display list needs before Fast3D can run it, so its size and
// the cases it must handle are part of the measurement.
//
//   lus_task rdram.bin task.txt out_dir shader_dir [frames]
//
// shader_dir is a folder archive holding shaders/opengl/default.shader.glsl
// from the libultraship checkout: its OpenGL renderer loads shaders through the
// resource manager, so the renderer cannot run without that subsystem.
//
// Writes out_dir/lus_fb.rgba5551 (320x240, console byte order) and prints the
// adapter's counts. Uses SDL3 and OpenGL; on a headless host run under Xvfb.
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "fast/backends/gfx_opengl.h"
#include "fast/backends/gfx_sdl.h"
#include "fast/debug/GfxDebugger.h"
#include "fast/interpreter.h"
#include "ship/config/ConsoleVariable.h"
#include "ship/resource/ResourceManager.h"
#include "ship/thread/ThreadPool.h"

namespace Fast {
void GfxSetInstance(std::shared_ptr<Interpreter> gfx);
}

namespace {
constexpr uint32_t RAM = 0x400000;
std::vector<uint8_t> swapped;   // word-swapped console image (as produced by framegen)
std::vector<uint8_t> bigEndian; // same bytes in console order, for textures and the colour image
uint32_t segments[16];

struct Counts {
    unsigned lists = 0, commands = 0, rewritten = 0, vertices = 0, dropped = 0;
} counts;

uint32_t word(uint32_t physical) { return *reinterpret_cast<uint32_t *>(&swapped[physical & (RAM - 4)]); }
uint32_t resolve(uint32_t address) { return (segments[(address >> 24) & 15] + (address & 0xFFFFFF)) & (RAM - 1); }

// Host copies that must outlive Run().
std::vector<std::unique_ptr<std::vector<Fast::F3DGfx>>> lists;
std::vector<std::unique_ptr<std::vector<Fast::F3DVtx>>> vertexArrays;
std::vector<std::unique_ptr<std::vector<int16_t>>> viewports;
std::map<uint32_t, Fast::F3DGfx *> translated;

Fast::F3DGfx *translate(uint32_t physical);

uintptr_t hostVertices(uint32_t physical, unsigned count) {
    auto out = std::make_unique<std::vector<Fast::F3DVtx>>(count);
    for (unsigned i = 0; i < count; i++) {
        const uint32_t a = physical + 16 * i;
        const uint32_t w0 = word(a), w1 = word(a + 4), w2 = word(a + 8), w3 = word(a + 12);
        Fast::F3DVtx_t &v = (*out)[i].v;
        v.ob[0] = int16_t(w0 >> 16); v.ob[1] = int16_t(w0); v.ob[2] = int16_t(w1 >> 16);
        v.flag = uint16_t(w1);
        v.tc[0] = int16_t(w2 >> 16); v.tc[1] = int16_t(w2);
        v.cn[0] = uint8_t(w3 >> 24); v.cn[1] = uint8_t(w3 >> 16); v.cn[2] = uint8_t(w3 >> 8); v.cn[3] = uint8_t(w3);
    }
    counts.vertices += count;
    vertexArrays.push_back(std::move(out));
    return reinterpret_cast<uintptr_t>(vertexArrays.back()->data());
}

uintptr_t hostViewport(uint32_t physical) {
    auto out = std::make_unique<std::vector<int16_t>>(8);
    for (int i = 0; i < 4; i++) {
        const uint32_t w = word(physical + 4 * i);
        (*out)[2 * i] = int16_t(w >> 16);
        (*out)[2 * i + 1] = int16_t(w);
    }
    viewports.push_back(std::move(out));
    return reinterpret_cast<uintptr_t>(viewports.back()->data());
}

Fast::F3DGfx *translate(uint32_t physical) {
    auto found = translated.find(physical);
    if (found != translated.end()) return found->second;
    auto out = std::make_unique<std::vector<Fast::F3DGfx>>();
    out->reserve(4096);
    translated[physical] = out->data();
    counts.lists++;
    for (uint32_t pc = physical;; pc += 8) {
        uint32_t w0 = word(pc), w1 = word(pc + 4);
        const uint8_t op = w0 >> 24;
        uintptr_t host = w1;
        counts.commands++;
        switch (op) {
        case 0xBC:  // G_MOVEWORD: keep segments here, hide them from Fast3D
            if ((w0 & 0xFF) == 0x06) {
                segments[(w0 >> 10) & 15] = w1 & (RAM - 1);
                counts.dropped++;
                w0 = 0x00000000; host = 0;  // G_SPNOOP
            }
            break;
        case 0x01:  // G_MTX: 16.16 words, already host-endian in the swapped image
            host = reinterpret_cast<uintptr_t>(&swapped[resolve(w1)]); counts.rewritten++; break;
        case 0x03:  // G_MOVEMEM: the only use is the viewport (index 0x80)
            host = hostViewport(resolve(w1)); counts.rewritten++; break;
        case 0x04:  // G_VTX (F3DEX 1.x): count in bits 10..15
            host = hostVertices(resolve(w1), (w0 >> 10) & 0x3F); counts.rewritten++; break;
        case 0x06:  // G_DL
            host = reinterpret_cast<uintptr_t>(translate(resolve(w1))); counts.rewritten++; break;
        case 0xFD: case 0xFF:  // G_SETTIMG, G_SETCIMG: console byte order
            host = reinterpret_cast<uintptr_t>(&bigEndian[resolve(w1)]); counts.rewritten++; break;
        default: break;
        }
        Fast::F3DGfx g{};
        g.words.w0 = w0;
        g.words.w1 = host;
        out->push_back(g);
        if (op == 0xB8 || (op == 0x06 && ((w0 >> 16) & 0xFF))) break;
    }
    Fast::F3DGfx *data = out->data();
    lists.push_back(std::move(out));
    return data;
}
}  // namespace

int main(int argc, char **argv) {
    if (argc < 5) { fprintf(stderr, "usage: %s rdram.bin task.txt out_dir shader_dir\n", argv[0]); return 2; }
    swapped.resize(RAM);
    FILE *f = fopen(argv[1], "rb");
    if (!f || fread(swapped.data(), 1, RAM, f) != RAM) { fprintf(stderr, "bad rdram\n"); return 2; }
    fclose(f);
    bigEndian.resize(RAM);
    for (uint32_t i = 0; i < RAM; i++) bigEndian[i] = swapped[i ^ 3];
    std::vector<uint32_t> task;
    std::ifstream in(argv[2]);
    for (std::string line; std::getline(in, line);) task.push_back(std::stoul(line, nullptr, 16));
    if (task.size() != 16) { fprintf(stderr, "bad task\n"); return 2; }

    Fast::F3DGfx *root = translate(task[12] & (RAM - 1));

    auto cvar = std::make_shared<Ship::ConsoleVariable>();
    auto pool = std::make_shared<Ship::ThreadPool>(1);
    auto resources = std::make_shared<Ship::ResourceManager>(pool, nullptr);
    resources->Init(nlohmann::json{ { "archivePaths", std::vector<std::string>{ argv[4] } } });
    auto wapi = new Fast::GfxWindowBackendSDL(nullptr, nullptr, cvar);
    auto rapi = new Fast::GfxRenderingAPIOGL(cvar, resources);
    auto gfx = std::make_shared<Fast::Interpreter>();
    Fast::GfxSetInstance(gfx);
    gfx->SetGfxDebugger(std::make_shared<Fast::GfxDebugger>());
    gfx->Init(wapi, rapi, "delta12", false, 320, 240, 0, 0, cvar, resources);
    Fast::gfx_set_target_ucode(UcodeHandlers::ucode_f3dex);
    std::unordered_map<Mtx *, MtxF> none;
    const int frames = (argc > 5) ? atoi(argv[5]) : 1;
    double first = 0, rest = 0;
    for (int i = 0; i < frames; i++) {
        auto t0 = std::chrono::steady_clock::now();
        gfx->StartFrame();
        gfx->Run(reinterpret_cast<Gfx *>(root), none);
        if (i + 1 < frames) gfx->EndFrame();
        double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        if (i == 0) first = ms; else rest += ms;
    }
    // Fast3D draws the game into its own framebuffer (the first one it creates
    // after the window's, id 1) and composites that to the window afterwards.
    static uint16_t readback[320 * 240];
    rapi->ReadFramebufferToCPU(1, 320, 240, readback);
    gfx->EndFrame();

    printf("first_frame_ms %.3f\n", first);
    if (frames > 1) printf("mean_frame_ms %.3f over %d\n", rest / (frames - 1), frames - 1);
    printf("lists %u commands %u rewritten %u vertices %u segment_words_dropped %u\n", counts.lists,
           counts.commands, counts.rewritten, counts.vertices, counts.dropped);
    // glReadPixels starts at the bottom row; store console byte order.
    std::ofstream fb(std::string(argv[3]) + "/lus_fb.rgba5551", std::ios::binary);
    for (int y = 239; y >= 0; y--)
        for (int x = 0; x < 320; x++) {
            const uint16_t v = readback[y * 320 + x];
            fb.put(char(v >> 8));
            fb.put(char(v));
        }
    return 0;
}
