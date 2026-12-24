#include "sdl_gpu.h"
#include "scene.h"
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlgpu3.h>
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <new>
#include <string>

struct Renderer {
    struct Slot {
        SDL_GPUTexture *texture;
        SDL_GPUTransferBuffer *upload;
        Uint32 image,palette;
        int w,h;
    } slots[SPRITE_LIMIT];
    SDL_Window *window;
    SDL_GPUDevice *device;
    SDL_GPUTextureFormat format;
    bool claimed, platform, backend;
    const char *mode;
    SDL_GPUTexture *actor, *scenery, *atlas;
    SDL_GPUTransferBuffer *atlas_upload;
    unsigned atlas_step;
    SDL_GPUTransferBuffer *upload;
    SDL_GPUTexture *foe;
    SDL_GPUTransferBuffer *foe_upload;
    Uint32 image, foe_image;
    struct Mark {
        SDL_GPUTexture *texture;
        int w, h;
    } marks[ART_COUNT];
    ImFont *medium, *regular;
};

void gpu_close(Renderer *r)
{
    if (!r) return;
    if (r->device) SDL_WaitForGPUIdle(r->device);
    for (auto &slot : r->slots) {
        if (slot.texture) SDL_ReleaseGPUTexture(r->device, slot.texture);
        if (slot.upload) SDL_ReleaseGPUTransferBuffer(r->device, slot.upload);
    }
    for (auto &mark : r->marks)
        if (mark.texture) SDL_ReleaseGPUTexture(r->device, mark.texture);
    if (r->atlas) SDL_ReleaseGPUTexture(r->device, r->atlas);
    if (r->atlas_upload) SDL_ReleaseGPUTransferBuffer(r->device, r->atlas_upload);
    if (r->scenery) SDL_ReleaseGPUTexture(r->device, r->scenery);
    if (r->foe) SDL_ReleaseGPUTexture(r->device, r->foe);
    if (r->foe_upload) SDL_ReleaseGPUTransferBuffer(r->device, r->foe_upload);
    if (r->actor) SDL_ReleaseGPUTexture(r->device, r->actor);
    if (r->upload) SDL_ReleaseGPUTransferBuffer(r->device, r->upload);
    if (r->backend) ImGui_ImplSDLGPU3_Shutdown();
    if (r->platform) ImGui_ImplSDL3_Shutdown();
    if (ImGui::GetCurrentContext()) ImGui::DestroyContext();
    if (r->claimed) SDL_ReleaseWindowFromGPUDevice(r->device, r->window);
    if (r->device) SDL_DestroyGPUDevice(r->device);
    delete r;
}

static Renderer *try_open(SDL_Window *window, const char *driver)
{
    auto r = new (std::nothrow) Renderer{};
    if (!r) { SDL_OutOfMemory(); return nullptr; }
    r->window = window;
    r->device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXBC,
                                    false, driver);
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
    // The front end decides when the pointer shows.
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    // The first font stays the default one of the HUD and the diagnostics.
    auto fonts = ImGui::GetIO().Fonts;
    fonts->AddFontDefault();
    ImFontConfig embedded;
    embedded.FontDataOwnedByAtlas = false;
    r->medium = fonts->AddFontFromMemoryTTF(const_cast<unsigned char *>(font_medium), int(font_medium_size), 0, &embedded);
    r->regular = fonts->AddFontFromMemoryTTF(const_cast<unsigned char *>(font_regular), int(font_regular_size), 0, &embedded);
    ImGui_ImplSDLGPU3_InitInfo init{};
    init.Device = d;
    init.ColorTargetFormat = r->format;
    r->platform = ImGui_ImplSDL3_InitForSDLGPU(window);
    r->backend = r->platform && ImGui_ImplSDLGPU3_Init(&init);
    if (!r->backend) { gpu_close(r); return nullptr; }
    return r;
}

Renderer *gpu_open(SDL_Window *window, const char *driver)
{
    // SDL checks its hint before the device name. Respect a user setting,
    // and let an explicit named CLI backend take precedence over it.
    if (driver && SDL_strcmp(driver,"auto") != 0) {
        SDL_SetHintWithPriority(SDL_HINT_GPU_DRIVER,driver,SDL_HINT_OVERRIDE);
        return try_open(window,driver);
    }
#ifdef _WIN32
    if (!driver && !SDL_GetHint(SDL_HINT_GPU_DRIVER)) {
        if (auto r = try_open(window,"vulkan")) return r;
        SDL_Log("Vulkan unavailable (%s), trying Direct3D 12",SDL_GetError());
        return try_open(window,"direct3d12");
    }
#endif
    return try_open(window,nullptr);
}

void gpu_event(const SDL_Event *e) { ImGui_ImplSDL3_ProcessEvent(e); }

namespace {
// Reuse one tessellator and the supplied SPIR-V/DXBC pipeline. Only this
// backend knows about ImDrawList. The scene has no ImGui or SDL dependency.
struct Painter final : Canvas {
    Renderer &r;
    SDL_GPUCommandBuffer *cmd;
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
    void text(Point p, float height, Color c, const char *s, float align, float tracking, bool strong) override {
        auto font = strong ? r.medium : r.regular;
        float px = letter(height), gap = tracking*scale;
        auto at = xy(p);
        if (align > 0) at.x -= align*advance(s, px, gap, font, nullptr, 0);
        at = {std::round(at.x), std::round(at.y)};
        advance(s, px, gap, font, &at, rgba(c));
    }
    float measure(const char *s, float height, float tracking, bool strong) override {
        return advance(s, letter(height), tracking*scale, strong ? r.medium : r.regular, nullptr, 0)/scale;
    }
    void mark(Art art, Point center, float height, float alpha) override;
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

static bool upload_texture(Renderer &r, SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *&texture,
                           SDL_GPUTransferBuffer *&buffer, const Uint32 *pixels,
                           int side, int width, int height)
{
    return upload_texture(r, cmd, texture, buffer, pixels, side, side, width, height);
}

// Drawn from the vector file whenever the size on screen changes, so one
// texel is always one pixel. Runs before the render pass of the frame.
void Painter::mark(Art art, Point center, float height, float alpha)
{
    auto &m = r.marks[art];
    // Physical pixels. Window coordinates are coarser on a scaled desktop.
    float density = std::max(1.f, ImGui::GetIO().DisplayFramebufferScale.y), pixel = scale*density;
    int h = int(std::round(height*pixel)), w = int(std::round(height*pixel*art_aspect(art)));
    if (alpha <= 0 || w < 1 || h < 1) return;
    if (!m.texture || m.w != w+2 || m.h != h+2) {
        if (m.texture) SDL_ReleaseGPUTexture(r.device, m.texture);
        m = {nullptr, w+2, h+2};
        SDL_GPUTransferBuffer *buffer = nullptr;
        auto pixels = art_pixels(art, m.w, m.h, 1);
        bool ok = pixels && upload_texture(r, cmd, m.texture, buffer, pixels, m.w, m.h, m.w, m.h);
        if (buffer) SDL_ReleaseGPUTransferBuffer(r.device, buffer);
        SDL_free(pixels);
        if (!ok) {
            SDL_Log("Logo: %s", SDL_GetError());
            if (m.texture) SDL_ReleaseGPUTexture(r.device, m.texture);
            m = {};
            return;
        }
    }
    auto at = xy(center);
    ImVec2 a{std::round(at.x*density - m.w*.5f)/density, std::round(at.y*density - m.h*.5f)/density};
    list->AddImage((ImTextureID)(intptr_t)m.texture, a, {a.x + m.w/density, a.y + m.h/density}, {0,0}, {1,1},
                   IM_COL32(255,255,255,int(255*std::min(alpha,1.f)+.5f)));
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
    const auto &o = p.opponent;
    if (p.round && r.foe_image != o.image) {
        if (!upload_texture(r, cmd, r.foe, r.foe_upload, f.opponent_pixels, MAX_SIDE, o.width, o.height))
            return false;
        r.foe_image = o.image;
    }
    if (r.image == p.image) return true;
    if (!upload_texture(r, cmd, r.actor, r.upload, f.pixels, MAX_SIDE, p.width, p.height)) return false;
    r.image = p.image;
    return true;
}

static bool upload_stage(Renderer &r, SDL_GPUCommandBuffer *cmd, const StageView &view)
{
    if (view.queue) {
        if (!view.count || (r.atlas && r.atlas_step == view.state->step)) return true;
        if (!upload_texture(r, cmd, r.atlas, r.atlas_upload, view.queue->pixels,
                            QUEUE_SIDE, QUEUE_SIDE, static_cast<int>(view.queue->rows))) return false;
        r.atlas_step = view.state->step;
        return true;
    }
    if (!view.scene) return true;
    if (!r.scenery) {
        SDL_GPUTransferBuffer *buffer = nullptr;
        bool ok = upload_texture(r, cmd, r.scenery, buffer, view.scene->atlas,
                                 ATLAS_SIDE, ATLAS_SIDE, ATLAS_SIDE);
        if (buffer) SDL_ReleaseGPUTransferBuffer(r.device, buffer);
        if (!ok) return false;
    }
    for (unsigned i=0; i<view.count; ++i) {
        const SpriteView &s = view.actors[i];
        auto &slot = r.slots[i];
        if (!s.rgba || (s.image == slot.image && s.palette == slot.palette &&
                        s.w == slot.w && s.h == slot.h)) continue;
        if (!upload_texture(r, cmd, slot.texture, slot.upload, s.rgba, MAX_SIDE, s.w, s.h)) return false;
        slot.image = s.image;
        slot.palette = s.palette;
        slot.w = s.w;
        slot.h = s.h;
    }
    return true;
}

// The simulation already chose the order, including any foreground walls.
// Keep screen panels and culled world geometry in the same 320x240 aperture.
static void campaign_frame(Painter &canvas, const Renderer &r, const QueueView &queue)
{
    if (!queue.count) return;
    auto list = canvas.list;
    auto &io = ImGui::GetPlatformIO();
    list->PushClipRect(canvas.xy({160,0}),canvas.xy({1120,720}),true);
    list->AddCallback(io.DrawCallback_SetSamplerNearest,nullptr);
    list->PushTexture((ImTextureID)(intptr_t)r.atlas);
    list->PrimReserve(6*queue.count,4*queue.count);
    for (unsigned i=0; i<queue.count; ++i) {
        auto base=list->_VtxCurrentIdx;
        for (int j : {1,0,3,1,3,2}) list->PrimWriteIdx(ImDrawIdx(base+j));
        for (auto &p : queue.quads[i].vertex)
            list->PrimWriteVtx(canvas.xy({640+3*p.x,360+3*p.y}),{p.u,p.v},p.tint);
    }
    list->PopTexture();
    list->AddCallback(io.DrawCallback_SetSamplerLinear,nullptr);
    list->PopClipRect();
}

static void temple_stage(Painter &canvas, const Renderer &r, const StageView &v)
{
    const auto &s = *v.state;
    auto list = canvas.list;
    auto xy = [&](float x,float y) { return canvas.xy({x,y}); };
    auto label = [&](float center, float y, float size, ImU32 tint, const std::string &value) {
        float px = canvas.scale*size;
        auto font = ImGui::GetFont();
        float half = font->CalcTextSizeA(px,10000,0,value.c_str()).x*.5f;
        auto at = xy(center,y);
        list->AddText(font,px,{at.x-half,at.y},tint,value.c_str());
    };
    constexpr ImU32 white = IM_COL32(241,243,237,255), ice = IM_COL32(126,222,247,255);
    constexpr ImU32 amber = IM_COL32(255,188,86,255), panel = IM_COL32(8,10,14,218);
    canvas.wash({0,0},{1280,720},0x000000ff,0x000000ff);
    if (s.ended) {
        label(640,315,36,white,"GAME OVER");
        label(640,394,20,ice,"R OR LOW PUNCH   RESTART     /     ESC   QUIT");
        return;
    }
    if (v.queue) {
        campaign_frame(canvas,r,*v.queue);
        return;
    }
    if (!v.scene) {
        label(640,288,24,amber,"ABSOLUTE ZERO   /   I");
        label(640,332,48,white,s.stage<0 ? "GAME OVER" : s.stage ? "TEMPLE COMPLETE" : "TEMPLE");
        if (s.stage<0) label(640,417,20,ice,"R OR LOW PUNCH   RESTART     /     ESC   QUIT");
        if (s.stage>0) label(640,417,20,ice,"TEMPLE REFERENCE COMPLETE     -     R OR LOW PUNCH   RESTART");
        return;
    }
    const float unit = 3.0f;
    auto project = [&](float x,float y){ return xy(640+unit*x,360+unit*y); };
    list->PushClipRect(xy(0,0),xy(1280,720),true);
    auto &io = ImGui::GetPlatformIO();
    list->AddCallback(io.DrawCallback_SetSamplerNearest,nullptr);
    // The stage meshes and moving objects use the same atlas as practice.
    // Paint foreground geometry after the sprite plane.
    auto geometry = [&](bool front) {
        list->PushTexture((ImTextureID)(intptr_t)r.scenery);
        for (unsigned i=0; i<v.scene->count; ++i) {
            auto &q = v.scene->quads[i];
            if ((q.depth < 4*490) != front) continue;
            list->PrimReserve(6,4);
            auto base = list->_VtxCurrentIdx;
            for (int j : {1,0,3,1,3,2}) list->PrimWriteIdx(ImDrawIdx(base+j));
            for (auto &p : q.p)
                list->PrimWriteVtx(project(p.x,p.y),{(p.u+.5f)/ATLAS_SIDE,(p.v+.5f)/ATLAS_SIDE},p.tint);
        }
        list->PopTexture();
    };
    for (int i=LAYER_PIECES-1; i>=0; --i) {
        const auto &l=v.layers[i];
        const float d=ATLAS_SIDE;
        list->AddImage((ImTextureID)(intptr_t)r.scenery,project(l.x,l.y),project(l.x+l.w,l.y+l.h),
                       {l.u/d,l.v/d},{(l.u+l.w)/d,(l.v+l.h)/d},l.tint);
    }
    geometry(false);
    for (unsigned i=0; i<v.count; ++i) {
        const auto &p=v.actors[i];
        if (p.rope) {
            list->AddRectFilled(project(p.x-2,p.y),project(p.x+2,p.y+p.height),IM_COL32(121,91,54,255));
            list->AddLine(project(p.x-1,p.y),project(p.x-1,p.y+p.height),IM_COL32(226,190,119,255),2*canvas.scale);
        }
        if (p.shadow && p.ground>=p.y+p.height-6 && p.ground<132)
            list->AddEllipseFilled(project(p.x+p.width*.5f,p.ground),
                                   {74*canvas.scale,9*canvas.scale},IM_COL32(0,0,0,108));
    }
    for (unsigned i=0; i<v.count; ++i) {
        const auto &p=v.actors[i];
        if (p.rope) continue;
        float u=float(p.w)/MAX_SIDE, t=float(p.h)/MAX_SIDE;
        list->AddImage((ImTextureID)(intptr_t)r.slots[i].texture,project(p.x,p.y),
                       project(p.x+p.width,p.y+p.height),{p.flip_x?u:0,p.flip_y?t:0},
                       {p.flip_x?0:u,p.flip_y?0:t});
    }
    geometry(true);
    list->AddCallback(io.DrawCallback_SetSamplerLinear,nullptr);
    list->PopClipRect();
    auto bar = [&](float x,float y,int hp,int full,ImU32 tint,const std::string &name) {
        list->AddRectFilled(xy(x-8,y-6),xy(x+274,y+43),panel,4*canvas.scale);
        label(x+133,y,17,white,name+"    "+std::to_string(std::max(0,hp)));
        list->AddRectFilled(xy(x,y+24),xy(x+266,y+35),IM_COL32(70,37,36,255));
        if (hp>0) list->AddRectFilled(xy(x,y+24),xy(x+266*std::min(1.f,float(hp)/full),y+35),tint);
    };
    bar(30,26,s.player.health,166,ice,"SUB-ZERO");
    list->AddRectFilled(xy(30,64),xy(296,68),IM_COL32(45,52,72,255));
    list->AddRectFilled(xy(30,64),xy(30+266*std::clamp(s.mana/166.f,0.f,1.f),68),IM_COL32(92,128,255,255));
    int nearest = 1000;
    const FighterState *target = nullptr;
    for (int i=0; i<s.enemy_count; ++i) {
        const auto &foe = s.enemies[i];
        int distance = std::abs(foe.x-s.player.x);
        if (distance<nearest && foe.health>0) { target=&foe; nearest=distance; }
    }
    if (target) {
        bool boss = target->kind==0x12;
        bar(984,26,target->health,boss ? 332 : 83,amber,boss ? "SCORPION" : "GUARD");
    }
    list->AddRectFilled(xy(437,20),xy(843,54),panel,4*canvas.scale);
    label(640,28,17,white,"LIVES "+std::to_string(s.lives)+"    XP "+std::to_string(s.xp)+
          "    POWER "+std::to_string(s.tier)+"    POINT "+std::to_string(s.selector));
    if (s.inventory) {
        list->AddRectFilled(xy(0,0),xy(1280,720),IM_COL32(0,0,0,125));
        list->AddRectFilled(xy(248,116),xy(1032,598),IM_COL32(9,16,26,241),8*canvas.scale);
        list->AddRectFilled(xy(248,116),xy(1032,120),ice);
        label(640,148,25,white,"TEMPLE    /    INVENTORY");
        label(411,211,19,s.power_page ? white : ice,"ITEMS");
        label(798,211,19,s.power_page ? ice : white,s.power_page ? "POWER "+std::to_string(s.power_index+1) : "DETAILS");
        int row=0;
        for (int i=0; i<10; i++) {
            if (!s.items[i][0]) continue;
            float y=251+26.f*row++;
            bool selected=!s.power_page && i==s.item_slot;
            if (selected) list->AddRectFilled(xy(298,y-3),xy(524,y+21),IM_COL32(27,70,96,255));
            label(411,y,19,selected ? ice : white,s.items[i]);
        }
        if (!row) label(411,251,18,white,"EMPTY");
        for (int i=0; i<12; i++)
            if (s.description[i][0]) label(798,251.f+22*i,18,i ? white : amber,s.description[i]);
        label(640,524,16,ice,"UP / DOWN   Select       D / RT   Use       I / BACK   Close");
        label(640,553,16,white,"SHIFT / LB   Items and powers        LEFT / RIGHT   Browse powers");
    }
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
    auto fighter = [&](const auto &pose, SDL_GPUTexture *texture, float cx, float cy) {
        list->AddEllipseFilled(xy(cx,foot),{76*canvas.scale,8*canvas.scale},IM_COL32(0,0,0,124));
        float left = cx - unit*pose.dx, top = cy - unit*(116+pose.dy);
        float u = float(pose.width)/MAX_SIDE, v = float(pose.height)/MAX_SIDE;
        list->AddImage((ImTextureID)(intptr_t)texture, xy(left,top),
                       xy(left+unit*pose.width,top+unit*pose.height),
                       {pose.flipped ? u : 0, pose.vertical ? v : 0},
                       {pose.flipped ? 0 : u, pose.vertical ? 0 : v});
    };
    float foe = 640 + float(f.foe_x - f.temple->camera_x) * unit / 2;
    if (p.round) fighter(p.opponent, r.foe, foe, foot + float(f.foe_y) * unit / 2);
    fighter(p, r.actor, x, y);
    list->AddCallback(io.DrawCallback_SetSamplerLinear, nullptr);
    if (!p.round) return;

    // Keep the fight readable with the development overlay hidden.
    auto label = [&](float center, float baseline, float height, ImU32 color, const std::string &text) {
        float pixels = height*canvas.scale;
        auto font = ImGui::GetFont();
        float half = font->CalcTextSizeA(pixels, 10000, 0, text.c_str()).x*.5f;
        auto at = xy(center,baseline);
        list->AddText(font, pixels, {at.x-half,at.y}, color, text.c_str());
    };
    const auto white = IM_COL32(239,243,247,255);
    const auto panel = IM_COL32(7,13,21,223);
    list->AddRectFilled(xy(292,21),xy(988,100),panel,8*canvas.scale);
    for (int i = 0; i < 2; ++i) {
        float start = i ? 700 : 580, span = i ? 268 : -268;
        auto tint = i ? IM_COL32(255,174,92,255) : IM_COL32(99,217,255,255);
        auto bar = [&](float end, ImU32 color) {
            list->AddRectFilled(xy(std::min(start,end),64),xy(std::max(start,end),79),color);
        };
        bar(start+span, IM_COL32(58,64,76,255));
        if (p.hp[i]) bar(start+span*p.hp[i]/ROUND_HP, p.impact[i]>5 ? white : tint);
        for (int j = 1; j < 10; ++j) {
            float at = start+span*j/10;
            list->AddLine(xy(at,75),xy(at,79),panel);
        }
        label(start+span*.5f,33,20,tint, (i ? "OPPONENT   " : "SUB-ZERO   ") + std::to_string(p.hp[i]));
        label(start+span*.5f,82,14,white, "WINS  " + std::to_string(p.wins[i]));
        if (p.impact[i]) {
            float at = i ? foe : x;
            auto flash = p.guarded[i] ? IM_COL32(141,240,255,255) : IM_COL32(255,226,147,255);
            label(at, 248+2*p.impact[i], 21, flash, p.guarded[i] ? "BLOCK" : "HIT");
        }
    }
    label(640,34,15,white,"ROUND");
    label(640,52,32,white,std::to_string(p.round));
    if (p.round_delay) {
        list->AddRectFilled(xy(510,152),xy(770,201),panel,6*canvas.scale);
        label(640,163,24,white,p.hp[0] ? "ROUND WON" : "ROUND LOST");
    }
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
    bool duel = f.player && f.player->round;
    bool small = (duel || f.stage) && size.x < 1150;
    float top = f.stage ? 82 : small ? 8 + size.y/7 : 16;
    ImGui::SetNextWindowPos({16,top});
    ImGui::Begin("Timing", nullptr, flags);
    ImGui::TextColored(mint,"%s", f.stage ? "ABSOLUTE ZERO" : duel ? "ABSOLUTE ZERO   /   III" : f.player ? "ABSOLUTE ZERO   /   II" : "NIGHT SIGNAL");
    ImGui::Spacing();
    ImGui::Text("%5.1f FPS   %5.2f ms mean", f.fps, f.mean_ms);
    if (!small) ImGui::PlotLines("##ms", f.intervals, int(f.samples), f.samples == 120 ? int(f.cursor) : 0,
                     nullptr, 0, std::max(20.f, f.peak_ms), {198,32});
    if (!small) ImGui::TextColored(muted,"Peak %5.2f ms   Cap %s", f.peak_ms, f.cap ? std::to_string(f.cap).c_str() : "off");
    if (!small) ImGui::Text("%s  /  %s", SDL_GetGPUDeviceDriver(r.device), r.mode);
    ImGui::End();
    ImGui::SetNextWindowPos({size.x-16,top}, ImGuiCond_Always, {1,0});
    ImGui::Begin("State", nullptr, flags);
    ImGui::TextColored(mint,"30 Hz   /   tick %llu", (unsigned long long)f.view.tick);
    if (!small) ImGui::Text("Alpha %.3f   %s", f.view.alpha, f.view.cut ? "CUT" : f.blend ? "BLEND" : "LATEST");
    if (!small) ImGui::Text("Late %llu   %s", (unsigned long long)f.late, f.pad ? "Pad + keys" : "Keyboard");
    if (f.stage && !small) {
        const auto &s=*f.stage->state;
        ImGui::Text("Bank %02X   Retry %d   XP %d",s.overlay,s.selector,s.xp);
        ImGui::Text("X %d   Y %d",s.player.x,s.player.y);
        if (auto queue=f.stage->queue) {
            ImGui::Text("%u quads  %u textures",queue->count,queue->textures);
            ImGui::Text("%u blended  %u missing",queue->interpolated,queue->missing);
        } else ImGui::Text("%u sprites  %u quads",f.stage->count,f.temple ? f.temple->count : 0);
    }
    if (f.player && !small) {
        const auto &p = *f.player;
        ImGui::TextColored(mint, "Action %03X   Pad %04X", p.action, p.buttons);
        ImGui::Text("Phase %u/%u   Wait %u", p.timer, p.period, p.wait);
        ImGui::Text("Stream 87 + %05X", p.cursor);
        ImGui::Text("X %6.1f   Y %6.1f", f.view.x, f.view.y);
        ImGui::Text("Strikes %u   Wall %u", p.hits_tested, p.contacts);
        if (duel) {
            ImGui::TextColored(mint,"Opponent %03X   Wait %u",p.opponent.action,p.opponent.wait);
            ImGui::Text("Hits %u/%u   Blocks %u/%u",p.hits[0],p.hits[1],p.guards[0],p.guards[1]);
            ImGui::Text("Live %u   Released %u",p.processes,p.retirements);
            ImGui::Text("Handoffs %u",p.switches);
            ImGui::Text("Palette refs %u", p.references);
            ImGui::Text("XP %u    Tier %u", p.xp, p.tier);
        } else ImGui::Text("Temple    %u quads", f.temple->count);
    }
    ImGui::TextColored(muted,"Trace  %08X", (unsigned)f.digest);
    ImGui::End();
    ImGui::SetNextWindowPos({size.x*.5f,size.y-14}, ImGuiCond_Always, {.5f,1});
    ImGui::Begin("Controls", nullptr, flags);
    if (f.can_drop) ImGui::TextColored(mint, "Drop your MKMSZ.z64 here to play");
    if (f.player || f.stage) {
        if (f.pad) {
            ImGui::TextUnformatted("Stick / D-pad  Move     X/A  Punch     Y/B  Kick");
            ImGui::TextColored(muted, f.front ? "LB  Run    RB  Block    LT  Turn    Start  Pause"
                                      : "LB  Run    RB  Block    LT  Turn    Start  HUD");
            if (f.stage) ImGui::TextUnformatted("RT  Use     Back  Inventory");
        } else {
            ImGui::TextUnformatted("Arrows  Move     A/Z  Punch     S/X  Kick     C  Turn");
            ImGui::TextColored(muted,f.front ? "Shift  Run    Space  Block    F1  HUD    Esc  Pause"
                                      : "Shift  Run    Space  Block    F1  HUD    Esc  Quit");
            if (f.stage) ImGui::TextUnformatted(f.front ? "D  Use    I  Inventory" : "D  Use    I  Inventory    R  Restart");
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
    if ((f->player && !upload_player(*r, cmd, *f)) || (f->stage && !upload_stage(*r,cmd,*f->stage))) {
        SDL_SubmitGPUCommandBuffer(cmd);
        return PRESENT_FAILED;
    }
    ImGui_ImplSDLGPU3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    Painter painter(*r, cmd);
    if (f->stage) temple_stage(painter, *r, *f->stage);
    else if (f->player) practice(painter, *r, *f);
    else if (!f->front) night_signal(painter, f->view);
    if (f->front) front_end(painter, *f->front);
    if (f->overlay && !(f->stage && f->stage->state->inventory)) telemetry(*f, *r, painter.size);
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
