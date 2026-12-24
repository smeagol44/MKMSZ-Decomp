#pragma once
#include <SDL3/SDL.h>
#include <byward/scene.h>
#include <cstddef>

// Draws a SceneQuad list into a texture of its own, before the pass that
// shows it.
class ScenePass {
public:
    // The finished picture of w * h pixels, valid until the next call, or
    // NULL with an SDL error.
    SDL_GPUTexture *draw(SDL_GPUDevice *device, SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *atlas, const SceneLook &look,
                         const SceneQuad *quads, std::size_t count, int w, int h);
    void close(SDL_GPUDevice *device);

private:
    struct Target {
        SDL_GPUTexture *texture;
        int w, h;
        SDL_GPUSampleCount samples;
    };
    bool open(SDL_GPUDevice *device);
    bool reserve(SDL_GPUDevice *device, std::size_t count);
    bool target(SDL_GPUDevice *device, Target &t, int w, int h, SDL_GPUSampleCount samples);
    SDL_GPUGraphicsPipeline *quads(SDL_GPUDevice *device, SDL_GPUSampleCount samples);

    SDL_GPUShader *shaders[4] = {};
    SDL_GPUGraphicsPipeline *drawing[4] = {}, *scaling = nullptr;
    SDL_GPUSampler *sampler = nullptr;
    SDL_GPUBuffer *corners = nullptr, *order = nullptr;
    SDL_GPUTransferBuffer *upload = nullptr;
    std::size_t room = 0;
    // Several samples per pixel, one, and the size of the window.
    Target many{}, plain{}, shown{};
};
