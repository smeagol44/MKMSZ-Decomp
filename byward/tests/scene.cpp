// The scene pass on whatever GPU or software driver there is, without a
// window. Reads its pictures back. 77 tells CTest that there is none.
#include "../render/scene.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {
constexpr int SIDE = 64;
using Shot = std::vector<Uint8>;
struct Bench {
    SDL_GPUDevice *device;
    SDL_GPUTexture *atlas;
    ScenePass pass;
};

[[noreturn]] void fail(int line, const char *what)
{
    std::fprintf(stderr, "scene test line %d: %s (%s)\n", line, what, SDL_GetError());
    std::exit(1);
}
#define CHECK(x) do { if (!(x)) fail(__LINE__, #x); } while (0)

SDL_GPUTexture *load(SDL_GPUDevice *d)
{
    // 4 x 4 texels: red grows to the right and green downwards. The last
    // column is what a clamped read must not reach.
    Uint32 texels[16];
    for (Uint32 y = 0; y < 4; ++y)
        for (Uint32 x = 0; x < 4; ++x) texels[4 * y + x] = x == 3 ? 0xffff0000 : 0xff000000 | y * 80 << 8 | x * 80;
    SDL_GPUTextureCreateInfo info{};
    info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
    info.width = info.height = 4;
    info.layer_count_or_depth = info.num_levels = 1;
    auto texture = SDL_CreateGPUTexture(d, &info);
    SDL_GPUTransferBufferCreateInfo size{SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, sizeof texels, 0};
    auto upload = SDL_CreateGPUTransferBuffer(d, &size);
    CHECK(texture && upload);
    auto to = SDL_MapGPUTransferBuffer(d, upload, false);
    CHECK(to);
    SDL_memcpy(to, texels, sizeof texels);
    SDL_UnmapGPUTransferBuffer(d, upload);
    auto cmd = SDL_AcquireGPUCommandBuffer(d);
    auto copy = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTextureTransferInfo from{upload, 0, 4, 4};
    SDL_GPUTextureRegion region{};
    region.texture = texture;
    region.w = region.h = 4;
    region.d = 1;
    SDL_UploadToGPUTexture(copy, &from, &region, false);
    SDL_EndGPUCopyPass(copy);
    CHECK(SDL_SubmitGPUCommandBuffer(cmd));
    SDL_ReleaseGPUTransferBuffer(d, upload);
    return texture;
}

Shot shoot(Bench &b, const SceneLook &look, const std::vector<SceneQuad> &quads)
{
    SDL_GPUTransferBufferCreateInfo size{SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD, SIDE * SIDE * 4, 0};
    auto download = SDL_CreateGPUTransferBuffer(b.device, &size);
    auto cmd = SDL_AcquireGPUCommandBuffer(b.device);
    CHECK(download && cmd);
    auto picture = b.pass.draw(b.device, cmd, b.atlas, look, quads.data(), quads.size(), SIDE, SIDE);
    CHECK(picture);
    auto copy = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTextureRegion region{};
    region.texture = picture;
    region.w = region.h = SIDE;
    region.d = 1;
    SDL_GPUTextureTransferInfo to{download, 0, SIDE, SIDE};
    SDL_DownloadFromGPUTexture(copy, &region, &to);
    SDL_EndGPUCopyPass(copy);
    auto fence = SDL_SubmitGPUCommandBufferAndAcquireFence(cmd);
    CHECK(fence && SDL_WaitForGPUFences(b.device, true, &fence, 1));
    SDL_ReleaseGPUFence(b.device, fence);
    auto bytes = static_cast<const Uint8 *>(SDL_MapGPUTransferBuffer(b.device, download, false));
    CHECK(bytes);
    Shot shot(bytes, bytes + SIDE * SIDE * 4);
    SDL_UnmapGPUTransferBuffer(b.device, download);
    SDL_ReleaseGPUTransferBuffer(b.device, download);
    return shot;
}

// One unit is one pixel at distance 32, with 0, 0 in the middle.
SceneQuad quad(float left, float top, float right, float bottom, Uint32 tint, SceneTexture texture = SCENE_PLAIN,
               float texels = 4)
{
    SceneQuad q{};
    q.corner[0] = {left, top, 32, 0, 0, tint};
    q.corner[1] = {right, top, 32, texels, 0, tint};
    q.corner[2] = {right, bottom, 32, texels, texels, tint};
    q.corner[3] = {left, bottom, 32, 0, texels, tint};
    q.right = 2;
    q.bottom = 3;
    q.texture = Uint8(texture);
    return q;
}

bool is(const Shot &s, int x, int y, int r, int g, int b)
{
    const Uint8 *p = &s[std::size_t((y * SIDE + x) * 4)];
    if (std::abs(p[0] - r) <= 2 && std::abs(p[1] - g) <= 2 && std::abs(p[2] - b) <= 2 && p[3] == 255) return true;
    std::fprintf(stderr, "%d, %d is %d %d %d %d and not %d %d %d\n", x, y, p[0], p[1], p[2], p[3], r, g, b);
    return false;
}

// Pixels against the average of many points under each of them. The texture of
// load() starts at `left` and its texels are `size` pixels large. With `lines`
// it was first drawn that small, one pixel for each point in the middle.
bool averages(const Shot &s, float left, float size, int lines)
{
    constexpr int POINTS = 100;
    const auto texel = [&](float at) {
        if (lines) at = (std::floor(at * float(lines) / SIDE) + .5f) * SIDE / float(lines);
        return std::clamp(int(std::floor((at - left) / size)), 0, 3);
    };
    const int first = int(std::ceil(left)), end = std::min(SIDE, int(std::floor(left + 4 * size)));
    for (int y = first; y < end; ++y)
        for (int x = first; x < end; ++x) {
            float red = 0, green = 0;
            for (int i = 0; i < POINTS; ++i) {
                const float in = (float(i) + .5f) / POINTS;
                red += 80 * float(std::min(texel(float(x) + in), 2)) / POINTS;
                green += 80 * float(texel(float(y) + in)) / POINTS;
            }
            const Uint8 *p = &s[std::size_t((y * SIDE + x) * 4)];
            if (std::abs(p[0] - red) > 2.5f || std::abs(p[1] - green) > 2.5f) {
                std::fprintf(stderr, "%d, %d is %d %d and not %.1f %.1f (%.2f, %.2f, %d)\n", x, y, p[0], p[1], double(red),
                             double(green), double(left), double(size), lines);
                return false;
            }
        }
    return end > first;
}

void run(Bench &b)
{
    SceneLook look{32, 32, 32, 0, 1, SCENE_AS_CONSOLE, SCENE_SCALE_CLEAN};
    CHECK(is(shoot(b, look, {}), 5, 5, 0, 0, 0));

    // Place, order, blending and light.
    auto shot = shoot(b, look, {quad(-32, -32, 0, 0, 0xff0000c8), quad(-16, -16, 16, 16, 0xff00c800),
                                quad(-16, 16, 16, 32, 0x80ffffff), quad(0, -32, 16, -16, 0x80ffffff)});
    CHECK(is(shot, 0, 0, 200, 0, 0) && is(shot, 15, 15, 200, 0, 0) && is(shot, 16, 16, 0, 200, 0));
    CHECK(is(shot, 47, 47, 0, 200, 0) && is(shot, 48, 47, 0, 0, 0) && is(shot, 20, 55, 128, 128, 128));
    auto shine = quad(-32, -32, 0, 0, 0x80404040);
    shine.light = 1;
    CHECK(is(shoot(b, look, {quad(-32, -32, 0, 0, 0xff0000c8), shine}), 8, 8, 232, 32, 32));

    // Hard texels are 16 pixels wide and never beyond the last one in use.
    for (auto filter : {SCENE_AS_CONSOLE, SCENE_NEAREST, SCENE_CLEAN}) {
        look.filter = filter;
        shot = shoot(b, look, {quad(-32, -32, 32, 32, 0xffffffff, SCENE_HARD)});
        CHECK(is(shot, 8, 8, 0, 0, 0) && is(shot, 24, 8, 80, 0, 0) && is(shot, 40, 56, 160, 240, 0));
        CHECK(is(shot, 56, 24, 160, 80, 0) && is(shot, 17, 8, 80, 0, 0) && is(shot, 30, 8, 80, 0, 0));
    }
    // Soft ones meet halfway between two centers.
    for (auto filter : {SCENE_AS_CONSOLE, SCENE_BLENDED}) {
        look.filter = filter;
        shot = shoot(b, look, {quad(-32, -32, 32, 32, 0xffffffff, SCENE_SOFT)});
        CHECK(is(shot, 8, 8, 2, 2, 0) && is(shot, 16, 8, 42, 2, 0) && is(shot, 24, 40, 82, 162, 0));
    }

    // Textures follow the distance and colors the screen. What comes too
    // close is cut off.
    look.filter = SCENE_NEAREST;
    auto floor = quad(-100, 8, 100, 8, 0xffffffff, SCENE_HARD);
    floor.corner[0].z = floor.corner[1].z = 96;
    shot = shoot(b, look, {floor});
    // Rows 34.7 to 40 of the screen show distances 96 to 32.
    CHECK(is(shot, 32, 33, 0, 0, 0) && is(shot, 32, 35, 160, 80, 0) && is(shot, 32, 36, 160, 160, 0));
    CHECK(is(shot, 32, 37, 160, 240, 0) && is(shot, 32, 39, 160, 240, 0) && is(shot, 32, 41, 0, 0, 0));
    floor.corner[2].z = floor.corner[3].z = -400;
    CHECK(is(shoot(b, look, {floor}), 32, 32, 0, 0, 0));

    // Fewer lines than the window has: 24 on 64.
    look.filter = SCENE_AS_CONSOLE;
    look.lines = 24;
    const auto bar = quad(-32, -32, -32 + 8 * 64 / 24.f, 32, 0xffffffff);
    look.scaling = SCENE_SCALE_NEAREST;
    shot = shoot(b, look, {bar});
    CHECK(is(shot, 20, 9, 255, 255, 255) && is(shot, 21, 9, 0, 0, 0));
    look.scaling = SCENE_SCALE_CLEAN;
    shot = shoot(b, look, {bar});
    // The border lies at 21.33, a third into this pixel.
    CHECK(is(shot, 20, 9, 255, 255, 255) && is(shot, 21, 9, 85, 85, 85) && is(shot, 22, 9, 0, 0, 0));
    // At whole and at uneven sizes every pixel is the average of what it covers.
    // Only multiples of 4, where no small pixel has its middle on a seam.
    const auto all = quad(-32, -32, 32, 32, 0xffffffff, SCENE_HARD);
    for (int lines : {4, 12, 16, 24, 28, 32, 40, 48, 60}) {
        look.lines = unsigned(lines);
        CHECK(averages(shoot(b, look, {all}), 0, 16, lines));
    }
    look.lines = 0;
    look.filter = SCENE_CLEAN;
    for (float size : {16.f, 13.7f, 8.f, 5.3f, 3.f, 2.5f, 1.4f, 1.f})
        for (float left : {0.f, .3f, .5f, 2.8f}) {
            const float from = left - 32, to = from + 4 * size;
            CHECK(averages(shoot(b, look, {quad(from, from, to, to, 0xffffffff, SCENE_HARD)}), left, size, 0));
        }
    look.filter = SCENE_AS_CONSOLE;
    look.lines = 24;
    look.scaling = SCENE_SCALE_BLENDED;
    shot = shoot(b, look, {bar});
    const int soft = shot[(9 * SIDE + 20) * 4];
    CHECK(soft > 140 && soft < 250);

    // A fine quad and what follows it keep the window's lines, also where the
    // rest is drawn with fewer, and lie over it.
    look.scaling = SCENE_SCALE_NEAREST;
    look.lines = 8;
    auto fine = quad(-32, -32, 5, 32, 0xff0000ff);
    fine.fine = 1;
    shot = shoot(b, look, {quad(-32, -32, 5, 32, 0xffffffff), quad(8, -32, 32, 32, 0xff00ff00), fine, quad(5, -32, 6, 0, 0xffff0000)});
    CHECK(is(shot, 36, 40, 255, 0, 0) && is(shot, 37, 40, 255, 255, 255) && is(shot, 37, 10, 0, 0, 255) &&
          is(shot, 38, 10, 255, 255, 255));
    CHECK(is(shot, 41, 10, 0, 255, 0) && is(shot, 5, 5, 255, 0, 0));

    // Smooth edges, where the driver has them.
    look.lines = 0;
    look.samples = 4;
    if (SDL_GPUTextureSupportsSampleCount(b.device, SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, SDL_GPU_SAMPLECOUNT_4)) {
        shot = shoot(b, look, {quad(-31.5f, -32, 0, 32, 0xffffffff)});
        CHECK(is(shot, 0, 9, 128, 128, 128) && is(shot, 1, 9, 255, 255, 255));
    } else
        std::puts("no 4 samples here");
}
}

int main(int, char **)
{
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen,windows,x11,wayland");
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::printf("no video driver: %s\n", SDL_GetError());
        return 77;
    }
    Bench b{SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXBC, false, nullptr), nullptr, {}};
    if (!b.device) {
        std::printf("no GPU driver: %s\n", SDL_GetError());
        return 77;
    }
    std::printf("%s, %s\n", SDL_GetCurrentVideoDriver(), SDL_GetGPUDeviceDriver(b.device));
    b.atlas = load(b.device);
    run(b);
    b.pass.close(b.device);
    SDL_ReleaseGPUTexture(b.device, b.atlas);
    SDL_DestroyGPUDevice(b.device);
    SDL_Quit();
    std::puts("scene pass ok");
}
