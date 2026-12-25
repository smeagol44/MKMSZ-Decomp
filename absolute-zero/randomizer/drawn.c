#include "drawn.h"
#include <string.h>

enum { BALLS = 6, SHADE = BALLS, EDGE = 13, LIGHT = 14, CENTER = DRAWN_SIDE / 2 };

unsigned drawn_frames(Drawn drawn)
{
    return drawn == DRAWN_KEY ? BALLS : 1;
}

/* A light goes around the ring of the important ones. */
static void ring(unsigned frame, bool lit, uint8_t *pixels)
{
    static const int8_t at[BALLS][2] = {{0, -6}, {5, -3}, {5, 3}, {0, 6}, {-5, 3}, {-5, -3}};
    for (int i = 0; i < BALLS; ++i)
        for (int y = -4; y <= 4; ++y)
            for (int x = -4; x <= 4; ++x) {
                const int far = x * x + y * y;
                if (far > 18) continue;
                int color = far > 11 ? EDGE : x + y > 2 ? 1 + SHADE + i : 1 + i;
                if (lit && (unsigned)i == frame && (x + 1) * (x + 1) + (y + 1) * (y + 1) <= 2) color = LIGHT;
                uint8_t *p = &pixels[(CENTER + at[i][1] + y) * DRAWN_SIDE + CENTER + at[i][0] + x];
                /* Edges don't cut into a ball that is there already. */
                if (color != EDGE || !*p) *p = (uint8_t)color;
            }
}

static void doorway(uint8_t *pixels)
{
    static const char *const rows[DRAWN_SIDE] = {
        "........eeeee........", ".....eee32223eee.....", "....e33222222233e....", "...e3322eeeeee233e...", "..e322ee555555ee23e..",
        "..e32e5566666655e2e..", ".e322e5666666665e23e.", ".e32e566677776665e2e.", ".e32e566777777665e2e.", ".e32e566778877665e2e.",
        ".e32e566778877665e2e.", ".e32e566778877665e2e.", ".e32e566778877665e2e.", ".e32e566777777665e2e.", ".e32e566777777665e2e.",
        ".e32e566677776665e2e.", ".e32e566677776665e2e.", ".e32e566666666665e2e.", "ee332e6666666666e233e", "e33332eeeeeeeeee23333", "eeeeeeeeeeeeeeeeeeeee"};
    for (int y = 0; y < DRAWN_SIDE; ++y)
        for (int x = 0; x < DRAWN_SIDE; ++x) {
            const char c = rows[y][x];
            pixels[y * DRAWN_SIDE + x] = (uint8_t)(c == '.' ? 0 : c == 'e' ? EDGE : c - '0');
        }
}

void drawn_picture(Drawn drawn, unsigned frame, uint8_t *pixels)
{
    memset(pixels, 0, DRAWN_SIDE * DRAWN_SIDE);
    if (drawn == DRAWN_WAY) doorway(pixels);
    else ring(frame, drawn == DRAWN_KEY, pixels);
}

static uint16_t color(uint32_t rgb)
{
    return (uint16_t)((rgb >> 19 & 31) | (rgb >> 11 & 31) << 5 | (rgb >> 3 & 31) << 10);
}

/* part of 256 of the way from a to b */
static uint32_t mix(uint32_t a, uint32_t b, uint32_t part)
{
    uint32_t out = 0;
    for (int i = 0; i < 24; i += 8) out |= ((a >> i & 255) * (256 - part) + (b >> i & 255) * part) / 256 << i;
    return out;
}

void drawn_palette(Drawn drawn, uint16_t *colors)
{
    /* The six of Archipelago's own mark. */
    static const uint32_t balls[BALLS] = {0xc97682, 0x75c275, 0xca94c2, 0xd9a07d, 0x767ebd, 0xeee391};
    static const uint32_t way[] = {0, 0xf4d98a, 0xc9963a, 0x6e4a18, 0x14264a, 0x2a5a96, 0x6cb4e6, 0xe6f8ff};
    memset(colors, 0, DRAWN_COLORS * sizeof *colors);
    colors[EDGE] = color(0x101018);
    colors[LIGHT] = color(0xffffff);
    if (drawn == DRAWN_WAY)
        for (unsigned i = 1; i <= 8; ++i) colors[i] = color(way[i - 1] ? way[i - 1] : 0x101018);
    else
        for (unsigned i = 0; i < BALLS; ++i) {
            const uint32_t c = drawn == DRAWN_KEY ? balls[i] : mix(balls[i], 0x707884, 150);
            colors[1 + i] = color(c);
            colors[1 + SHADE + i] = color(mix(c, 0x101018, 100));
        }
}
