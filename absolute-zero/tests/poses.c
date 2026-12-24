/* Private pipe to stock.py. No framebuffer, media output or trace files. */
#include "cartridge.h"
#include "route.h"
#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

static bool emit(void *context, const PlayerPose *p, PlayerInput *next)
{
    (void)context;
    next->buttons = route_at(p->tick);
    next->pressed = next->buttons & ~p->buttons;
    printf("%u %u %u %d %d %d %d %u %u %u %u %u %u %d %d %d %d %d %d %u %u\n",
           next->buttons, p->tick, p->action, p->x, p->y, p->vx, p->vy, p->image,
           p->cursor, p->period, p->timer, p->wait, p->buttons, p->flipped,
           p->vertical, p->dx, p->dy, p->width, p->height, p->hits_tested, p->contacts);
    return p->tick < ROUTE_TICKS;
}

int main(void)
{
#ifdef _WIN32
    _setmode(_fileno(stdin), _O_BINARY);
#endif
    FighterMedia media;
    uint8_t *image = malloc(ROM_SIZE);
    bool loaded = image && fread(image, 1, ROM_SIZE, stdin) == ROM_SIZE &&
                  fgetc(stdin) == EOF && media_open(&media, image, ROM_SIZE);
    free(image);
    if (!loaded) return 1;
    const char *error = player_run(&media, emit, NULL, NULL);
    media_close(&media);
    if (error) fprintf(stderr, "%s\n", error);
    return error ? 1 : 0;
}
