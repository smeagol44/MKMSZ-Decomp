#include <byward/artwork.h>
#include <byward/canvas.h>
#include <byward/renderer.h>
#include "scene.hpp"
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlgpu3.h>
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <new>
#include <vector>

struct Renderer {
    struct Slot {
        SDL_GPUTexture *texture;
        SDL_GPUTransferBuffer *upload;
        bool filled;
        uint64_t key;
        int side, tall, w, h;
    } slots[Canvas::TEXTURES];
    struct Mark {
        const unsigned char *svg;
        float aspect;
        SDL_GPUTexture *texture;
        int w, h;
    };
    std::vector<Mark> marks;
    ScenePass scenes;
    SDL_Window *window;
    SDL_GPUDevice *device;
    SDL_GPUTextureFormat format;
    SDL_FColor clear;
    bool claimed, platform, backend, sync;
    const char *mode;
    std::string name; // driver and presentation mode
    ImFont *faces[RENDERER_FACES];
};

void renderer_close(Renderer *r)
{
    if (!r) return;
    if (r->device) SDL_WaitForGPUIdle(r->device);
    for (auto &slot : r->slots) {
        if (slot.texture) SDL_ReleaseGPUTexture(r->device, slot.texture);
        if (slot.upload) SDL_ReleaseGPUTransferBuffer(r->device, slot.upload);
    }
    for (auto &mark : r->marks)
        if (mark.texture) SDL_ReleaseGPUTexture(r->device, mark.texture);
    if (r->device) r->scenes.close(r->device);
    if (r->backend) ImGui_ImplSDLGPU3_Shutdown();
    if (r->platform) ImGui_ImplSDL3_Shutdown();
    if (ImGui::GetCurrentContext()) ImGui::DestroyContext();
    if (r->claimed) SDL_ReleaseWindowFromGPUDevice(r->device, r->window);
    if (r->device) SDL_DestroyGPUDevice(r->device);
    delete r;
}

// Prefer mailbox, which neither waits nor tears. Immediate can tear. Vsync
// is guaranteed as a fallback.
static void choose_mode(Renderer *r, bool sync)
{
    r->sync = sync;
    r->mode = "vsync";
    bool chosen = false;
    for (auto mode : {SDL_GPU_PRESENTMODE_MAILBOX, SDL_GPU_PRESENTMODE_IMMEDIATE}) {
        if (sync || chosen || !SDL_WindowSupportsGPUPresentMode(r->device, r->window, mode)) continue;
        chosen = SDL_SetGPUSwapchainParameters(r->device, r->window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, mode);
        if (chosen) r->mode = mode == SDL_GPU_PRESENTMODE_MAILBOX ? "mailbox" : "immediate";
    }
    if (!chosen)
        SDL_SetGPUSwapchainParameters(r->device, r->window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, SDL_GPU_PRESENTMODE_VSYNC);
    r->name = std::string(SDL_GetGPUDeviceDriver(r->device)) + "  /  " + r->mode;
}

const char *renderer_backend(const Renderer *r)
{
    return r->name.c_str();
}

void renderer_sync(Renderer *r, bool sync)
{
    if (r && r->sync != sync) choose_mode(r, sync);
}

static Renderer *try_open(SDL_Window *window, const char *driver, const RendererConfig *config)
{
    auto r = new (std::nothrow) Renderer{};
    if (!r) { SDL_OutOfMemory(); return nullptr; }
    r->window = window;
    r->clear = config->clear;
    r->device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXBC,
                                    false, driver);
    auto d = r->device;
    if (d) r->claimed = SDL_ClaimWindowForGPUDevice(d, window);
    if (!r->claimed) { renderer_close(r); return nullptr; }
    choose_mode(r, config->sync);
    r->format = SDL_GetGPUSwapchainTextureFormat(d, window);
    SDL_Log("SDL %s / %s / %s / %s", SDL_GetCurrentVideoDriver(), SDL_GetGPUDeviceDriver(d),
            SDL_GetStringProperty(SDL_GetGPUDeviceProperties(d), SDL_PROP_GPU_DEVICE_NAME_STRING, "?"),
            r->mode);
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    ImGui::GetStyle().FontSizeBase = 16;
    ImGui::GetIO().LogFilename = nullptr;
    // The game decides when the pointer shows.
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    // The first font stays the default one of labels and diagnostics.
    auto fonts = ImGui::GetIO().Fonts;
    fonts->AddFontDefault();
    ImFontConfig embedded;
    embedded.FontDataOwnedByAtlas = false;
    auto font = [&](Asset file) {
        return fonts->AddFontFromMemoryTTF(const_cast<unsigned char *>(file.bytes), int(file.size), 0, &embedded);
    };
    ImFont *last = fonts->Fonts[0];
    for (int i = 0; i < RENDERER_FACES; ++i) {
        if (config->faces[i].bytes)
            if (auto loaded = font(config->faces[i])) last = loaded;
        r->faces[i] = last;
    }
    ImGui_ImplSDLGPU3_InitInfo init{};
    init.Device = d;
    init.ColorTargetFormat = r->format;
    r->platform = ImGui_ImplSDL3_InitForSDLGPU(window);
    r->backend = r->platform && ImGui_ImplSDLGPU3_Init(&init);
    if (!r->backend) { renderer_close(r); return nullptr; }
    return r;
}

Renderer *renderer_open(SDL_Window *window, const char *driver, const RendererConfig *config)
{
    // SDL checks its hint before the device name. Respect a user setting,
    // and let an explicit named CLI backend take precedence over it.
    if (driver && SDL_strcmp(driver,"auto") != 0) {
        SDL_SetHintWithPriority(SDL_HINT_GPU_DRIVER,driver,SDL_HINT_OVERRIDE);
        return try_open(window,driver,config);
    }
#ifdef _WIN32
    if (!driver && !SDL_GetHint(SDL_HINT_GPU_DRIVER)) {
        if (auto r = try_open(window,"vulkan",config)) return r;
        SDL_Log("Vulkan unavailable (%s), trying Direct3D 12",SDL_GetError());
        return try_open(window,"direct3d12",config);
    }
#endif
    return try_open(window,nullptr,config);
}

void renderer_event(const SDL_Event *e) { ImGui_ImplSDL3_ProcessEvent(e); }

namespace {
// Reuse one tessellator and the supplied SPIR-V/DXBC pipeline. Only this
// backend knows about ImDrawList. A game's pictures have no ImGui or SDL
// dependency.
struct Painter final : Canvas {
    Renderer &r;
    SDL_GPUCommandBuffer *cmd;
    bool failed = false;
    Painter(Renderer &renderer, SDL_GPUCommandBuffer *commands) : r(renderer), cmd(commands) {}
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
    void ellipse(Point p, float rx, float ry, Color c) override {
        list->AddEllipseFilled(xy(p), {rx*scale, ry*scale}, rgba(c));
    }
    void clip(Point a, Point b) override { list->PushClipRect(xy(a), xy(b), true); }
    void unclip() override { list->PopClipRect(); }
    void wash(Point a, Point b, Color top, Color bottom) override {
        list->AddRectFilledMultiColor(xy(a), xy(b), rgba(top), rgba(top), rgba(bottom), rgba(bottom));
    }
    void box(Point a, Point b, float radius, Color c) override {
        list->AddRectFilled(xy(a), xy(b), rgba(c), radius*scale);
    }
    void outline(Point a, Point b, float radius, Color c, float w) override {
        list->AddRect(xy(a), xy(b), rgba(c), radius*scale, 0, w*scale);
    }
    void cover(Color top, Color bottom) override {
        list->AddRectFilledMultiColor({0,0}, size, rgba(top), rgba(top), rgba(bottom), rgba(bottom));
    }
    // Whole pixels, so that text stays sharp at any window size.
    float letter(float size) const { return std::max(6.f, std::round(size*scale)); }
    float advance(const char *s, float px, float gap, ImFont *font, const ImVec2 *at, ImU32 tint) {
        if (gap <= 0) {
            if (at) list->AddText(font, px, *at, tint, s);
            return font->CalcTextSizeA(px, FLT_MAX, 0, s).x;
        }
        float x = 0;
        while (*s) {
            const char *end = s+1;
            while ((*end & 0xc0) == 0x80) ++end;
            if (at) list->AddText(font, px, {at->x+x, at->y}, tint, s, end);
            x += font->CalcTextSizeA(px, FLT_MAX, 0, s, end).x + gap;
            s = end;
        }
        return x-gap;
    }
    ImFont *face(unsigned number) const { return r.faces[std::min(number, unsigned(RENDERER_FACES)-1)]; }
    ImVec2 begin(Point p, float px, float gap, ImFont *font, const char *s, float align) {
        auto at = xy(p);
        if (align > 0) at.x -= align*advance(s, px, gap, font, nullptr, 0);
        return {std::round(at.x), std::round(at.y)};
    }
    void text(Point p, float height, Color c, const char *s, float align, float tracking, unsigned number) override {
        const float px = letter(height), gap = tracking*scale;
        const auto at = begin(p, px, gap, face(number), s, align);
        advance(s, px, gap, face(number), &at, rgba(c));
    }
    float measure(const char *s, float height, float tracking, unsigned number) override {
        return advance(s, letter(height), tracking*scale, face(number), nullptr, 0)/scale;
    }
    void letters(Point p, float height, const Ink &ink, const char *s, float align, float tracking, unsigned number) override {
        const float px = letter(height), gap = tracking*scale;
        const auto font = face(number);
        const auto at = begin(p, px, gap, font, s, align);
        auto pass = [&](float dx, float dy, Color c) {
            const ImVec2 to{at.x + dx, at.y + dy};
            advance(s, px, gap, font, &to, rgba(c));
        };
        if (ink.drop & 255) pass(std::round(ink.fall.x*scale), std::round(ink.fall.y*scale), ink.drop);
        if (ink.edge & 255) {
            const float w = std::max(1.f, ink.width*scale);
            const int steps = w < 2 ? 8 : 16;
            for (int i = 0; i < steps; ++i) pass(w*std::cos(6.2831853f*i/steps), w*std::sin(6.2831853f*i/steps), ink.edge);
        }
        const int first = list->VtxBuffer.Size;
        pass(0, 0, ink.top);
        if (ink.top == ink.bottom) return;
        // Shade between the height of a capital letter and the line below it.
        const float top = at.y + px*.2f, bottom = at.y + px*.82f;
        for (int i = first; i < list->VtxBuffer.Size; ++i) {
            auto &v = list->VtxBuffer[i];
            const float t = std::clamp((v.pos.y - top)/(bottom - top), 0.f, 1.f);
            ImU32 mixed = 0;
            for (int k = 0; k < 32; k += 8) {
                const float a = float(ink.top >> (24 - k) & 255), b = float(ink.bottom >> (24 - k) & 255);
                mixed |= ImU32(a + t*(b - a) + .5f) << k;
            }
            v.col = mixed;
        }
    }
    void label(Point p, float height, Color c, const char *s) override {
        float px = scale*height;
        auto font = ImGui::GetFont();
        float half = font->CalcTextSizeA(px, FLT_MAX, 0, s).x*.5f;
        auto at = xy(p);
        list->AddText(font, px, {at.x-half, at.y}, rgba(c), s);
    }
    static ImTextureID handle(SDL_GPUTexture *texture) { return (ImTextureID)(intptr_t)texture; }
    void mark(const Asset &svg, Point center, float height, float alpha) override;
    void load(unsigned slot, uint64_t key, const uint32_t *pixels, int side, int tall, int w, int h) override;
    void quads(unsigned slot, const std::vector<Corner> &corners) override {
        const int count = int(corners.size()/4);
        if (!count) return;
        list->PushTexture(handle(r.slots[slot].texture));
        list->PrimReserve(6*count, 4*count);
        for (int i = 0; i < count; ++i) {
            auto base = list->_VtxCurrentIdx;
            for (int j : {1,0,3,1,3,2}) list->PrimWriteIdx(ImDrawIdx(base+j));
            for (int j = 0; j < 4; ++j) {
                auto &p = corners[4*i+j];
                list->PrimWriteVtx(xy(p.at), {p.u,p.v}, p.tint);
            }
        }
        list->PopTexture();
    }
    void sprite(unsigned slot, Point a, Point b, Point uv0, Point uv1, Tint tint) override {
        list->AddImage(handle(r.slots[slot].texture), xy(a), xy(b), {uv0.x,uv0.y}, {uv1.x,uv1.y}, tint);
    }
    void crisp(bool on) override {
        auto &io = ImGui::GetPlatformIO();
        list->AddCallback(on ? io.DrawCallback_SetSamplerNearest : io.DrawCallback_SetSamplerLinear, nullptr);
    }
    void scene(unsigned slot, Point a, Point b, const SceneLook &look, const SceneQuad *quads,
               std::size_t count) override;
    Point window() const override { return {size.x, size.y}; }
    const char *backend() const override { return r.name.c_str(); }
    void panel(const char *id, Point at, Point pivot, const std::vector<PanelLine> &lines) override;
};

static bool upload_texture(Renderer &r, SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *&texture,
                           SDL_GPUTransferBuffer *&buffer, const Uint32 *pixels,
                           int side, int tall, int width, int height)
{
    if (!texture) {
        SDL_GPUTextureCreateInfo info{};
        info.type = SDL_GPU_TEXTURETYPE_2D;
        info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
        info.width = side;
        info.height = tall;
        info.layer_count_or_depth = info.num_levels = 1;
        texture = SDL_CreateGPUTexture(r.device, &info);
        SDL_GPUTransferBufferCreateInfo buf{};
        buf.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        buf.size = 4*side*tall;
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
    src.pixels_per_row = side;
    src.rows_per_layer = tall;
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

void Painter::load(unsigned index, uint64_t key, const uint32_t *pixels, int side, int tall, int w, int h)
{
    auto &slot = r.slots[index];
    if (slot.filled && slot.key == key && slot.w == w && slot.h == h) return;
    if (slot.texture && (slot.side != side || slot.tall != tall)) {
        SDL_ReleaseGPUTexture(r.device, slot.texture);
        SDL_ReleaseGPUTransferBuffer(r.device, slot.upload);
        slot = {};
    }
    slot.side = side;
    slot.tall = tall;
    slot.filled = upload_texture(r, cmd, slot.texture, slot.upload, pixels, side, tall, w, h);
    slot.key = key;
    slot.w = w;
    slot.h = h;
    if (!slot.filled) failed = true;
}

// In whole pixels of the window, so that showing it changes nothing.
void Painter::scene(unsigned slot, Point a, Point b, const SceneLook &look, const SceneQuad *quads, std::size_t count)
{
    const float density = std::max(1.f, ImGui::GetIO().DisplayFramebufferScale.y);
    const auto from = xy(a), to = xy(b);
    const float left = std::round(from.x*density), top = std::round(from.y*density);
    const int w = int(std::round(to.x*density) - left), h = int(std::round(to.y*density) - top);
    if (w < 1 || h < 1) return;
    auto picture = r.scenes.draw(r.device, cmd, r.slots[slot].texture, look, quads, count, w, h);
    if (!picture) { failed = true; return; }
    crisp(true);
    list->AddImage(handle(picture), {left/density, top/density}, {(left + w)/density, (top + h)/density});
    crisp(false);
}

// Drawn from the vector file whenever the size on screen changes, so one
// texel is always one pixel. Runs before the render pass of the frame.
void Painter::mark(const Asset &svg, Point center, float height, float alpha)
{
    auto known = std::find_if(r.marks.begin(), r.marks.end(), [&](auto &m) { return m.svg == svg.bytes; });
    if (known == r.marks.end()) known = r.marks.insert(known, {svg.bytes, artwork_aspect(svg), nullptr, 0, 0});
    auto &m = *known;
    // Physical pixels. Window coordinates are coarser on a scaled desktop.
    float density = std::max(1.f, ImGui::GetIO().DisplayFramebufferScale.y), pixel = scale*density;
    int h = int(std::round(height*pixel)), w = int(std::round(height*pixel*m.aspect));
    if (alpha <= 0 || w < 1 || h < 1) return;
    if (!m.texture || m.w != w+2 || m.h != h+2) {
        if (m.texture) SDL_ReleaseGPUTexture(r.device, m.texture);
        m = {m.svg, m.aspect, nullptr, w+2, h+2};
        SDL_GPUTransferBuffer *buffer = nullptr;
        auto pixels = artwork_pixels(svg, m.w, m.h, 1);
        bool ok = pixels && upload_texture(r, cmd, m.texture, buffer, pixels, m.w, m.h, m.w, m.h);
        if (buffer) SDL_ReleaseGPUTransferBuffer(r.device, buffer);
        SDL_free(pixels);
        if (!ok) {
            SDL_Log("Artwork: %s", SDL_GetError());
            if (m.texture) SDL_ReleaseGPUTexture(r.device, m.texture);
            m = {m.svg, m.aspect, nullptr, 0, 0};
            return;
        }
    }
    auto at = xy(center);
    ImVec2 a{std::round(at.x*density - m.w*.5f)/density, std::round(at.y*density - m.h*.5f)/density};
    list->AddImage(handle(m.texture), a, {a.x + m.w/density, a.y + m.h/density}, {0,0}, {1,1},
                   IM_COL32(255,255,255,int(255*std::min(alpha,1.f)+.5f)));
}

void Painter::panel(const char *id, Point at, Point pivot, const std::vector<PanelLine> &lines)
{
    const ImVec4 mint(.45f,1,.86f,1), white(.95f,.97f,1,1), muted(.65f,.77f,.87f,1);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(.025f,.063f,.123f,.86f));
    ImGui::PushStyleColor(ImGuiCol_Text, white);
    ImGui::PushStyleColor(ImGuiCol_PlotLines, mint);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(.07f,.13f,.21f,1));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {14,11});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 9);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
    ImGui::SetNextWindowPos({at.x,at.y}, ImGuiCond_Always, {pivot.x,pivot.y});
    ImGui::Begin(id, nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
                              ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings);
    for (auto &line : lines) {
        switch (line.tone) {
        case Tone::Normal: ImGui::TextUnformatted(line.text.c_str()); break;
        case Tone::Accent: ImGui::TextColored(mint, "%s", line.text.c_str()); break;
        case Tone::Muted: ImGui::TextColored(muted, "%s", line.text.c_str()); break;
        case Tone::Gap: ImGui::Spacing(); break;
        case Tone::Plot: {
            auto &m = *line.plot;
            ImGui::PlotLines("##plot", m.intervals, int(m.samples), m.samples == METER_LENGTH ? int(m.cursor) : 0,
                             nullptr, 0, std::max(20.f, m.peak_ms), {198,32});
        } break;
        }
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
        if (window) {
            SDL_GPUBlitInfo blit{};
            blit.source = {texture,0,0,0,0,w,h};
            blit.destination = {window,0,0,0,0,w,h};
            blit.load_op = SDL_GPU_LOADOP_DONT_CARE;
            SDL_BlitGPUTexture(cmd, &blit);
        }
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

Present present(Renderer *r, Picture draw, const void *frame, const char *capture)
{
    if (SDL_GetWindowFlags(r->window) & SDL_WINDOW_MINIMIZED) return PRESENT_SKIPPED;
    auto cmd = SDL_AcquireGPUCommandBuffer(r->device);
    if (!cmd) return PRESENT_FAILED;
    Uint32 w = 0, h = 0;
    SDL_GPUTexture *swap = nullptr;
    // A hidden window has nothing to show, but its picture can be saved.
    const bool hidden = capture && (SDL_GetWindowFlags(r->window) & SDL_WINDOW_HIDDEN);
    if (hidden) {
        int across = 0, down = 0;
        SDL_GetWindowSizeInPixels(r->window, &across, &down);
        w = Uint32(across);
        h = Uint32(down);
    } else if (!SDL_WaitAndAcquireGPUSwapchainTexture(cmd, r->window, &swap, &w, &h)) {
        SDL_CancelGPUCommandBuffer(cmd);
        return PRESENT_FAILED;
    }
    if (!swap && !hidden) return SDL_SubmitGPUCommandBuffer(cmd) ? PRESENT_SKIPPED : PRESENT_FAILED;
    Capture shot(r->device);
    if (capture && !shot.prepare(r->format,w,h)) {
        SDL_SubmitGPUCommandBuffer(cmd);
        return PRESENT_FAILED;
    }
    ImGui_ImplSDLGPU3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    Painter painter(*r, cmd);
    draw(&painter, frame);
    ImGui::Render();
    if (painter.failed) {
        SDL_SubmitGPUCommandBuffer(cmd);
        return PRESENT_FAILED;
    }
    auto data = ImGui::GetDrawData();
    ImGui_ImplSDLGPU3_PrepareDrawData(data, cmd);
    SDL_GPUColorTargetInfo target{};
    target.texture = capture ? shot.texture : swap;
    target.load_op = SDL_GPU_LOADOP_CLEAR;
    target.clear_color = r->clear;
    target.store_op = SDL_GPU_STOREOP_STORE;
    auto pass = SDL_BeginGPURenderPass(cmd, &target, 1, nullptr);
    if (!pass) {
        SDL_SubmitGPUCommandBuffer(cmd);
        return PRESENT_FAILED;
    }
    ImGui_ImplSDLGPU3_RenderDrawData(data, cmd, pass);
    SDL_EndGPURenderPass(pass);
    if (capture) shot.record(cmd, swap);
    if (!SDL_SubmitGPUCommandBuffer(cmd) || (capture && !shot.save(capture))) return PRESENT_FAILED;
    return PRESENT_OK;
}
