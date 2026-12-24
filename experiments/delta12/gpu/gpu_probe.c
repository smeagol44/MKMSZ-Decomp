/* Delta XII: SDL_GPU backend probe.
 *
 * For each GPU driver that this SDL build contains, create a device with the
 * same shader formats as byward/render/renderer.cpp, claim a window, clear and
 * present a few frames, and report what succeeded. It answers "which backend
 * would Aurora get, and does each one work on this machine" without changing
 * the production renderer. No game data is read.
 *
 *   gpu_probe [frames]          probe every driver
 *   SDL_GPU_DRIVER=vulkan aurora   the existing SDL hint that forces a backend
 */
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>

static int probe(const char *name, int frames)
{
    SDL_Window *window = SDL_CreateWindow("Delta XII GPU probe", 320, 240, 0);
    if (!window) {
        printf("%-12s window: FAIL %s\n", name, SDL_GetError());
        return 0;
    }
    SDL_PropertiesID props = SDL_CreateProperties();
    SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_SHADERS_SPIRV_BOOLEAN, true);
    SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_SHADERS_DXBC_BOOLEAN, true);
    SDL_SetStringProperty(props, SDL_PROP_GPU_DEVICE_CREATE_NAME_STRING, name);
    Uint64 t0 = SDL_GetTicksNS();
    SDL_GPUDevice *device = SDL_CreateGPUDeviceWithProperties(props);
    SDL_DestroyProperties(props);
    int ok = 0;
    if (!device) {
        printf("%-12s device: FAIL %s\n", name, SDL_GetError());
        goto done;
    }
    double create_ms = (SDL_GetTicksNS() - t0) / 1e6;
    const char *device_name = SDL_GetStringProperty(SDL_GetGPUDeviceProperties(device),
                                                    SDL_PROP_GPU_DEVICE_NAME_STRING, "?");
    if (!SDL_ClaimWindowForGPUDevice(device, window)) {
        printf("%-12s claim:  FAIL %s (%s)\n", name, SDL_GetError(), device_name);
        SDL_DestroyGPUDevice(device);
        goto done;
    }
    int presented = 0;
    Uint64 t1 = SDL_GetTicksNS();
    for (int i = 0; i < frames; i++) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {}
        SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(device);
        if (!cmd) break;
        SDL_GPUTexture *target = NULL;
        if (!SDL_WaitAndAcquireGPUSwapchainTexture(cmd, window, &target, NULL, NULL)) {
            SDL_CancelGPUCommandBuffer(cmd);
            break;
        }
        if (target) {
            SDL_GPUColorTargetInfo color = {0};
            color.texture = target;
            color.clear_color = (SDL_FColor){0.1f * (i % 10), 0.2f, 0.4f, 1.0f};
            color.load_op = SDL_GPU_LOADOP_CLEAR;
            color.store_op = SDL_GPU_STOREOP_STORE;
            SDL_EndGPURenderPass(SDL_BeginGPURenderPass(cmd, &color, 1, NULL));
            presented++;
        }
        if (!SDL_SubmitGPUCommandBuffer(cmd)) break;
    }
    SDL_WaitForGPUIdle(device);
    double frame_ms = presented ? (SDL_GetTicksNS() - t1) / 1e6 / presented : 0;
    ok = presented == frames;
    printf("%-12s %s  device \"%s\"  create %.1f ms  presented %d/%d  %.2f ms/frame\n", name,
           ok ? "OK  " : "FAIL", device_name, create_ms, presented, frames, frame_ms);
    SDL_ReleaseWindowFromGPUDevice(device, window);
    SDL_DestroyGPUDevice(device);
done:
    SDL_DestroyWindow(window);
    return ok;
}

int main(int argc, char **argv)
{
    int frames = argc > 1 ? atoi(argv[1]) : 60;
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        printf("SDL_Init: %s\n", SDL_GetError());
        return 2;
    }
    printf("SDL %d.%d.%d, video %s, hint SDL_GPU_DRIVER=%s\n", SDL_VERSIONNUM_MAJOR(SDL_GetVersion()),
           SDL_VERSIONNUM_MINOR(SDL_GetVersion()), SDL_VERSIONNUM_MICRO(SDL_GetVersion()),
           SDL_GetCurrentVideoDriver(), SDL_GetHint(SDL_HINT_GPU_DRIVER) ? SDL_GetHint(SDL_HINT_GPU_DRIVER) : "(unset)");
    /* What Aurora's call (no name, SPIR-V | DXBC) would pick. */
    SDL_GPUDevice *def = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXBC, false, NULL);
    printf("default      %s\n", def ? SDL_GetGPUDeviceDriver(def) : SDL_GetError());
    if (def) SDL_DestroyGPUDevice(def);
    int n = SDL_GetNumGPUDrivers(), working = 0;
    for (int i = 0; i < n; i++) {
        /* The hint outranks the creation property, so name each driver through it. */
        SDL_SetHintWithPriority(SDL_HINT_GPU_DRIVER, SDL_GetGPUDriver(i), SDL_HINT_OVERRIDE);
        working += probe(SDL_GetGPUDriver(i), frames);
    }
    printf("drivers %d, working %d\n", n, working);
    SDL_Quit();
    return working ? 0 : 1;
}
