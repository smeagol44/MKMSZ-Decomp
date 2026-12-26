#ifndef BYWARD_RENDERER_H
#define BYWARD_RENDERER_H
#include <SDL3/SDL.h>
#include <byward/asset.h>

/* One window on SDL_GPU: Vulkan, or Direct3D 12 where Vulkan is missing.
 * The game describes a frame on a Canvas (byward/canvas.h). It never sees a
 * device, a backend or a texture handle. */
typedef struct Renderer Renderer;
typedef struct Canvas Canvas; /* C++, byward/canvas.h */
typedef void (*Picture)(Canvas *canvas, const void *frame);
typedef enum { PRESENT_FAILED, PRESENT_SKIPPED, PRESENT_OK } Present;

enum { RENDERER_FACES = 8 };
typedef struct {
    Asset faces[RENDERER_FACES]; /* TrueType fonts of Canvas::text, by number */
    SDL_FColor clear;      /* outside whatever a picture covers */
    bool sync;             /* see renderer_sync */
} RendererConfig;

#ifdef __cplusplus
extern "C" {
#endif
/* driver is an SDL_GPU driver name, "auto", or NULL for the best order on
 * this system. */
Renderer *renderer_open(SDL_Window *window, const char *driver, const RendererConfig *config);
const char *renderer_backend(const Renderer *renderer);
/* Whether to wait for the display. Without it a frame shows as soon as the
 * system can do so, if possible without tearing. */
void renderer_sync(Renderer *renderer, bool sync);
void renderer_event(const SDL_Event *event);
void renderer_close(Renderer *renderer);
/* Draw and show one frame. capture, if any, names a PNG file that receives
 * the same pixels, also from a hidden window. */
Present present(Renderer *renderer, Picture draw, const void *frame, const char *capture);
#ifdef __cplusplus
}
#endif
#endif
