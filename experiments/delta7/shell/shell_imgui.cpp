// Dear ImGui overlay, headless: no window, no GPU backend.
//
// The overlay reads a const snapshot of the core each frame, builds a debug
// window with Dear ImGui and records the draw data it would hand to a
// renderer. The test checks that the simulation digest is the same with the
// overlay on and off, and reports the draw-list size and build cost. The font
// is the one compiled into Dear ImGui (ProggyClean); no game media is used.
#include <cstdio>
#include <ctime>
#include "imgui.h"
extern "C" {
#include "script.h"
}

static long long now_ns()
{
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000000000LL + ts.tv_nsec;
}

static uint32_t run(int rate, bool overlay, long long *build_ns, int *max_vtx, int *frames)
{
    ShellCore c; shell_init(&c);
    int next = 0;
    *build_ns = 0; *max_vtx = 0; *frames = 0;
    ImGuiIO &io = ImGui::GetIO();
    for (int64_t j = 0; j * 1000000000LL / rate <= RUN_NS; j++) {
        int64_t now = j * 1000000000LL / rate;
        while (next < SCRIPT_N && SCRIPT[next].t_ns <= now) shell_push(&c, SCRIPT[next++]);
        shell_advance(&c, now);
        if (!overlay) continue;
        const ShellCore &view = c;                 // read-only
        ShellDrawn d = shell_present(&view, now, 1);
        long long t0 = now_ns();
        io.DeltaTime = 1.0f / (float)rate;
        ImGui::NewFrame();
        ImGui::Begin("Aurora debug");
        ImGui::Text("tick %lld  x %.3f  pose %u  cut %u", (long long)view.ticks, (double)d.x_e9 / 1e9, d.pose, d.cut);
        ImGui::Text("queue %d  dropped %lld", (view.tail - view.head + SHELL_QUEUE) % SHELL_QUEUE, (long long)view.dropped_units);
        float frac = (float)(d.x_e9 / 1000000000LL + 6000) / 12000.0f;
        ImGui::ProgressBar(frac);
        ImGui::End();
        ImGui::Render();
        *build_ns += now_ns() - t0;
        ImDrawData *dd = ImGui::GetDrawData();
        if (dd->TotalVtxCount > *max_vtx) *max_vtx = dd->TotalVtxCount;
        (*frames)++;
    }
    return c.digest;
}

int main()
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.DisplaySize = ImVec2(1280, 800);           // Steam Deck panel size
    io.IniFilename = nullptr;
    unsigned char *pixels; int w, h;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &w, &h);  // build the embedded font atlas
    std::printf("imgui version %s atlas %dx%d\n", IMGUI_VERSION, w, h);
    for (int r = 0; r < RATES_N; r++) {
        long long b0, b1; int v0, v1, f0, f1;
        uint32_t off = run(RATES[r], false, &b0, &v0, &f0);
        uint32_t on = run(RATES[r], true, &b1, &v1, &f1);
        std::printf("imgui %d digest_off %08x digest_on %08x max_vtx %d frames %d mean_build_us %.1f\n",
                    RATES[r], off, on, v1, f1, f1 ? (double)b1 / f1 / 1000.0 : 0.0);
    }
    ImGui::DestroyContext();
    return 0;
}
