#include "sdl_gpu.h"
#include "scene.h"
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlgpu3.h>
#include <algorithm>
#include <new>
#include <string>

struct Renderer {
    SDL_Window *window;
    SDL_GPUDevice *device;
    SDL_GPUTextureFormat format;
    bool claimed, platform, backend;
    const char *mode;
    SDL_GPUTexture *actor, *scenery;
    SDL_GPUTransferBuffer *upload;
    Uint32 image;
};

void gpu_close(Renderer *r)
{
    if (!r) return;
    if (r->device) SDL_WaitForGPUIdle(r->device);
    if (r->scenery) SDL_ReleaseGPUTexture(r->device, r->scenery);
    if (r->actor) SDL_ReleaseGPUTexture(r->device, r->actor);
    if (r->upload) SDL_ReleaseGPUTransferBuffer(r->device, r->upload);
    if (r->backend) ImGui_ImplSDLGPU3_Shutdown();
    if (r->platform) ImGui_ImplSDL3_Shutdown();
    if (ImGui::GetCurrentContext()) ImGui::DestroyContext();
    if (r->claimed) SDL_ReleaseWindowFromGPUDevice(r->device, r->window);
    if (r->device) SDL_DestroyGPUDevice(r->device);
    delete r;
}

Renderer *gpu_open(SDL_Window *window)
{
    auto r = new (std::nothrow) Renderer{};
    if (!r) { SDL_OutOfMemory(); return nullptr; }
    r->window = window;
    r->device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXBC,
                                    false, nullptr);
    auto d = r->device;
    if (d) r->claimed = SDL_ClaimWindowForGPUDevice(d, window);
    if (!r->claimed) { gpu_close(r); return nullptr; }
    r->mode = "vsync";
    // Prefer mailbox. Immediate can tear. Vsync is guaranteed as a fallback.
    for (auto mode : {SDL_GPU_PRESENTMODE_MAILBOX, SDL_GPU_PRESENTMODE_IMMEDIATE}) {
        if (SDL_WindowSupportsGPUPresentMode(d, window, mode) &&
            SDL_SetGPUSwapchainParameters(d, window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, mode)) {
            r->mode = mode == SDL_GPU_PRESENTMODE_MAILBOX ? "mailbox" : "immediate";
            break;
        }
    }
    r->format = SDL_GetGPUSwapchainTextureFormat(d, window);
    SDL_Log("SDL %s / %s / %s / %s", SDL_GetCurrentVideoDriver(), SDL_GetGPUDeviceDriver(d),
            SDL_GetStringProperty(SDL_GetGPUDeviceProperties(d), SDL_PROP_GPU_DEVICE_NAME_STRING, "?"),
            r->mode);
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    ImGui::GetStyle().FontSizeBase = 16;
    ImGui::GetIO().LogFilename = nullptr;
    ImGui_ImplSDLGPU3_InitInfo init{};
    init.Device = d;
    init.ColorTargetFormat = r->format;
    r->platform = ImGui_ImplSDL3_InitForSDLGPU(window);
    r->backend = r->platform && ImGui_ImplSDLGPU3_Init(&init);
    if (!r->backend) { gpu_close(r); return nullptr; }
    return r;
}

void gpu_event(const SDL_Event *e) { ImGui_ImplSDL3_ProcessEvent(e); }

namespace {
// Reuse one tessellator and the supplied SPIR-V/DXBC pipeline. Only this
// backend knows about ImDrawList. The scene has no ImGui or SDL dependency.
struct Painter final : Canvas {
    ImDrawList *list = ImGui::GetBackgroundDrawList();
    ImVec2 size = ImGui::GetIO().DisplaySize;
    float scale = std::min(size.x/1280, size.y/720);
    ImVec2 xy(Point p) const {
        return {size.x/2 + scale*(p.x-640), size.y/2 + scale*(p.y-360)};
    }
    static ImU32 rgba(Color c) {
        return IM_COL32(c >> 24, (c >> 16) & 255, (c >> 8) & 255, c & 255);
    }
    void line(Point a, Point b, Color c, float w) override {
        list->AddLine(xy(a), xy(b), rgba(c), w*scale);
    }
    void triangle(Point a, Point b, Point d, Color c) override {
        list->AddTriangleFilled(xy(a), xy(b), xy(d), rgba(c));
    }
    void disc(Point p, float r, Color c) override {
        list->AddCircleFilled(xy(p), r*scale, rgba(c), r < 4 ? 8 : 48);
    }
    void wash(Point a, Point b, Color top, Color bottom) override {
        list->AddRectFilledMultiColor(xy(a), xy(b), rgba(top), rgba(top), rgba(bottom), rgba(bottom));
    }
};

static bool upload_texture(Renderer &r, SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *&texture,
                           SDL_GPUTransferBuffer *&buffer, const Uint32 *pixels,
                           int side, int width, int height)
{
    if (!texture) {
        SDL_GPUTextureCreateInfo info{};
        info.type = SDL_GPU_TEXTURETYPE_2D;
        info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
        info.width = info.height = side;
        info.layer_count_or_depth = info.num_levels = 1;
        texture = SDL_CreateGPUTexture(r.device, &info);
        SDL_GPUTransferBufferCreateInfo buf{};
        buf.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        buf.size = 4*side*side;
        buffer = SDL_CreateGPUTransferBuffer(r.device, &buf);
        if (!texture || !buffer) return false;
    }
    auto dst = static_cast<Uint32 *>(SDL_MapGPUTransferBuffer(r.device, buffer, true));
    if (!dst) return false;
    for (int y = 0; y < height; ++y)
        SDL_memcpy(dst + y*side, pixels + y*width, 4*width);
    SDL_UnmapGPUTransferBuffer(r.device, buffer);
    SDL_GPUTextureTransferInfo src{};
    src.transfer_buffer = buffer;
    src.pixels_per_row = src.rows_per_layer = side;
    SDL_GPUTextureRegion region{};
    region.texture = texture;
    region.w = width;
    region.h = height;
    region.d = 1;
    auto copy = SDL_BeginGPUCopyPass(cmd);
    if (!copy) return false;
    SDL_UploadToGPUTexture(copy, &src, &region, true);
    SDL_EndGPUCopyPass(copy);
    return true;
}

static bool upload_player(Renderer &r, SDL_GPUCommandBuffer *cmd, const Frame &f)
{
    if (!r.scenery) {
        SDL_GPUTransferBuffer *buffer = nullptr;
        bool ok = upload_texture(r, cmd, r.scenery, buffer, f.temple->atlas,
                                 ATLAS_SIDE, ATLAS_SIDE, ATLAS_SIDE);
        if (buffer) SDL_ReleaseGPUTransferBuffer(r.device, buffer);
        if (!ok) return false;
    }
    const PlayerPose &p = *f.player;
    if (r.image == p.image) return true;
    if (!upload_texture(r, cmd, r.actor, r.upload, f.pixels, MAX_SIDE, p.width, p.height)) return false;
    r.image = p.image;
    return true;
}

static void practice(Painter &canvas, const Renderer &r, const Frame &f)
{
    auto &p = *f.player;
    auto list = canvas.list;
    auto xy = [&](float x, float y) { return canvas.xy({x,y}); };
    const float unit = 2.5f;
    const float foot = 590;
    float x = 640 + float(f.view.x - f.temple->camera_x) * unit / 2;
    float y = foot + float(f.view.y) * unit / 2;
    auto &io = ImGui::GetPlatformIO();
    list->AddCallback(io.DrawCallback_SetSamplerNearest, nullptr);
    canvas.wash({0,0},{1280,720},0x171c24ff,0x35261dff);
    list->PushTexture((ImTextureID)(intptr_t)r.scenery);
    for (unsigned i = 0; i < f.temple->count; ++i) {
        auto &quad = f.temple->quads[i];
        list->PrimReserve(6,4);
        auto base = list->_VtxCurrentIdx;
        for (int index : {1,0,3,1,3,2}) list->PrimWriteIdx(ImDrawIdx(base + index));
        for (auto &v : quad.p)
            list->PrimWriteVtx(xy(640+unit*v.x,360+unit*v.y),
                               {(v.u+.5f)/ATLAS_SIDE,(v.v+.5f)/ATLAS_SIDE},v.tint);
    }
    list->PopTexture();
    list->AddEllipseFilled(xy(x,foot),{76*canvas.scale,8*canvas.scale},IM_COL32(0,0,0,124));
    float left = x - unit*p.dx;
    float top = y - unit*(116+p.dy);
    float u = float(p.width)/MAX_SIDE, v = float(p.height)/MAX_SIDE;
    list->AddImage((ImTextureID)(intptr_t)r.actor, xy(left,top), xy(left+unit*p.width,top+unit*p.height),
                   {p.flipped ? u : 0, p.vertical ? v : 0}, {p.flipped ? 0 : u, p.vertical ? 0 : v});
    list->AddCallback(io.DrawCallback_SetSamplerLinear, nullptr);
}

void telemetry(const Frame &f, const Renderer &r, ImVec2 size)
{
    const ImVec4 mint(.45f,1,.86f,1), white(.95f,.97f,1,1), muted(.65f,.77f,.87f,1);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(.025f,.063f,.123f,.86f));
    ImGui::PushStyleColor(ImGuiCol_Text, white);
    ImGui::PushStyleColor(ImGuiCol_PlotLines, mint);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(.07f,.13f,.21f,1));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {14,11});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 9);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
    const auto flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
                       ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings;
    ImGui::SetNextWindowPos({16,16});
    ImGui::Begin("Timing", nullptr, flags);
    ImGui::TextColored(mint,"%s", f.player ? "ABSOLUTE ZERO   /   II" : "AURORA  /  NIGHT SIGNAL");
    ImGui::Spacing();
    ImGui::Text("%5.1f FPS   %5.2f ms mean", f.fps, f.mean_ms);
    ImGui::PlotLines("##ms", f.intervals, int(f.samples), f.samples == 120 ? int(f.cursor) : 0,
                     nullptr, 0, std::max(20.f, f.peak_ms), {198,32});
    ImGui::TextColored(muted,"Peak %5.2f ms   Cap %s", f.peak_ms, f.cap ? std::to_string(f.cap).c_str() : "off");
    ImGui::Text("%s  /  %s", SDL_GetGPUDeviceDriver(r.device), r.mode);
    ImGui::End();
    ImGui::SetNextWindowPos({size.x-16,16}, ImGuiCond_Always, {1,0});
    ImGui::Begin("State", nullptr, flags);
    ImGui::TextColored(mint,"30 Hz   /   tick %llu", (unsigned long long)f.view.tick);
    ImGui::Text("Alpha %.3f   %s", f.view.alpha, f.view.cut ? "CUT" : f.blend ? "BLEND" : "LATEST");
    ImGui::Text("Late %llu   %s", (unsigned long long)f.late, f.pad ? "Pad + keys" : "Keyboard");
    if (f.player) {
        const auto &p = *f.player;
        ImGui::TextColored(mint, "Action %03X   Pad %04X", p.action, p.buttons);
        ImGui::Text("Phase %u/%u   Wait %u", p.timer, p.period, p.wait);
        ImGui::Text("Stream 87 + %05X", p.cursor);
        ImGui::Text("X %6.1f   Y %6.1f", f.view.x, f.view.y);
        ImGui::Text("Strikes %u   Wall %u", p.hits_tested, p.contacts);
        ImGui::Text("Temple    %u quads", f.temple->count);
    }
    ImGui::TextColored(muted,"Trace  %08X", (unsigned)f.digest);
    ImGui::End();
    ImGui::SetNextWindowPos({size.x*.5f,size.y-14}, ImGuiCond_Always, {.5f,1});
    ImGui::Begin("Controls", nullptr, flags);
    if (f.can_drop) ImGui::TextColored(mint, "Drop your MKMSZ.z64 here to play Temple practice");
    if (f.player) {
        if (f.pad) {
            ImGui::TextUnformatted("Stick / D-pad  Move     X/A  Punch     Y/B  Kick");
            ImGui::TextColored(muted, "LB  Run    RB  Block    R3  Turn    Start  HUD");
        } else {
            ImGui::TextUnformatted("Arrows  Move     A/Z  Punch     S/X  Kick     C  Turn");
            ImGui::TextColored(muted,"Shift  Run    Space  Block    F1  HUD    Esc  Quit");
        }
    } else if (f.pad) {
        ImGui::TextUnformatted("Stick / D-pad  Move     A  Flash     X  Warp");
        ImGui::TextColored(muted,"Start  HUD    RB  Cap    LB  Blend    Back  Quit");
    } else {
        ImGui::TextUnformatted("Arrows  Move      Space  Flash      X  Warp");
        ImGui::TextColored(muted,"F1 HUD   F2 Cap   F3 Blend   F11 Fullscreen   Esc Quit");
    }
    ImGui::End();
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(4);
}

// Capture only on explicit request. Swapchain textures are write-only.
// Draw into an intermediate target, then blit and read back the same pixels.
struct Capture {
    SDL_GPUDevice *d;
    SDL_GPUTexture *texture = nullptr;
    SDL_GPUTransferBuffer *buffer = nullptr;
    Uint32 w = 0, h = 0, stride = 0;
    SDL_PixelFormat pixels = SDL_PIXELFORMAT_UNKNOWN;

    explicit Capture(SDL_GPUDevice *device) : d(device) {}
    ~Capture() {
        if (buffer) SDL_ReleaseGPUTransferBuffer(d, buffer);
        if (texture) SDL_ReleaseGPUTexture(d, texture);
    }
    bool prepare(SDL_GPUTextureFormat format, Uint32 width, Uint32 height) {
        if (format == SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM) pixels = SDL_PIXELFORMAT_BGRA32;
        else if (format == SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM) pixels = SDL_PIXELFORMAT_RGBA32;
        else return SDL_SetError("Unsupported screenshot format");
        w = width; h = height;
        stride = (w + 63) & ~63u;
        if (!w || !h || w > 16384 || h > 16384) return SDL_SetError("Invalid capture size");
        SDL_GPUTextureCreateInfo info{};
        info.format = format;
        info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
        info.width = w; info.height = h;
        info.num_levels = info.layer_count_or_depth = 1;
        texture = SDL_CreateGPUTexture(d, &info);
        SDL_GPUTransferBufferCreateInfo download{SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD, stride*h*4, 0};
        buffer = SDL_CreateGPUTransferBuffer(d, &download);
        return texture && buffer;
    }
    void record(SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *window) {
        SDL_GPUBlitInfo blit{};
        blit.source = {texture,0,0,0,0,w,h};
        blit.destination = {window,0,0,0,0,w,h};
        blit.load_op = SDL_GPU_LOADOP_DONT_CARE;
        SDL_BlitGPUTexture(cmd, &blit);
        SDL_GPUTextureRegion source{texture,0,0,0,0,0,w,h,1};
        SDL_GPUTextureTransferInfo target{buffer,0,stride,h};
        auto copy = SDL_BeginGPUCopyPass(cmd);
        SDL_DownloadFromGPUTexture(copy, &source, &target);
        SDL_EndGPUCopyPass(copy);
    }
    bool save(const char *file) {
        if (!SDL_WaitForGPUIdle(d)) return false;
        auto data = SDL_MapGPUTransferBuffer(d, buffer, false);
        if (!data) return false;
        auto surface = SDL_CreateSurfaceFrom(int(w), int(h), pixels, data, int(stride*4));
        bool ok = surface && SDL_SavePNG(surface, file);
        SDL_DestroySurface(surface);
        SDL_UnmapGPUTransferBuffer(d, buffer);
        return ok;
    }
};
}

Present present(Renderer *r, const Frame *f, const char *capture)
{
    if (SDL_GetWindowFlags(r->window) & SDL_WINDOW_MINIMIZED) return PRESENT_SKIPPED;
    auto cmd = SDL_AcquireGPUCommandBuffer(r->device);
    if (!cmd) return PRESENT_FAILED;
    Uint32 w, h;
    SDL_GPUTexture *swap;
    if (!SDL_WaitAndAcquireGPUSwapchainTexture(cmd, r->window, &swap, &w, &h)) {
        SDL_CancelGPUCommandBuffer(cmd);
        return PRESENT_FAILED;
    }
    if (!swap) return SDL_SubmitGPUCommandBuffer(cmd) ? PRESENT_SKIPPED : PRESENT_FAILED;
    Capture shot(r->device);
    if (capture && !shot.prepare(r->format,w,h)) {
        SDL_SubmitGPUCommandBuffer(cmd);
        return PRESENT_FAILED;
    }
    if (f->player && !upload_player(*r, cmd, *f)) {
        SDL_SubmitGPUCommandBuffer(cmd);
        return PRESENT_FAILED;
    }
    ImGui_ImplSDLGPU3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    Painter painter;
    if (f->player) practice(painter, *r, *f);
    else night_signal(painter, f->view);
    if (f->overlay) telemetry(*f, *r, painter.size);
    ImGui::Render();
    auto draw = ImGui::GetDrawData();
    ImGui_ImplSDLGPU3_PrepareDrawData(draw, cmd);
    SDL_GPUColorTargetInfo target{};
    target.texture = capture ? shot.texture : swap;
    target.load_op = SDL_GPU_LOADOP_CLEAR;
    target.clear_color = {0.02f,0.05f,0.12f,1};
    target.store_op = SDL_GPU_STOREOP_STORE;
    auto pass = SDL_BeginGPURenderPass(cmd, &target, 1, nullptr);
    if (!pass) {
        SDL_SubmitGPUCommandBuffer(cmd);
        return PRESENT_FAILED;
    }
    ImGui_ImplSDLGPU3_RenderDrawData(draw, cmd, pass);
    SDL_EndGPURenderPass(pass);
    if (capture) shot.record(cmd, swap);
    if (!SDL_SubmitGPUCommandBuffer(cmd) || (capture && !shot.save(capture))) return PRESENT_FAILED;
    return PRESENT_OK;
}
