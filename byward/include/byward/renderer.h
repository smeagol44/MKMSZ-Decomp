#ifndef AURORA_SDL_GPU_H
#define AURORA_SDL_GPU_H
#include <SDL3/SDL.h>
#include "render.h"
#ifdef __cplusplus
extern "C" {
#endif
Renderer *gpu_open(SDL_Window *window, const char *driver);
void gpu_event(const SDL_Event *event);
void gpu_close(Renderer *renderer);
#ifdef __cplusplus
}
#endif
#endif
