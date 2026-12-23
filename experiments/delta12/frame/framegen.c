/* Build one graphics task with the game's own display-list emitters.
 *
 * The matching C for draw_begin_frame, the three node emitters, bucket
 * submission, list submission and the task patch is compiled unmodified
 * (host profile only) as an i386 program. RDRAM is mapped at its KSEG0
 * address, 0x80000000, so pointer arithmetic in those units produces the
 * same physical addresses the console would see.
 *
 * Output (build directory, never Git):
 *   rdram.bin  4 MiB in the word-swapped layout emulators and RT64 use
 *   task.txt   the 16 OSTask words after display_patch_graphics_task
 *
 * With --rom the resident image is copied in (static display lists,
 * viewport and microcode). Without it, two empty stand-in lists replace
 * the static lists and no microcode is present. That mode is media-free
 * and exists only for the census and layout tests.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

typedef struct { short x, y, z, pad, s, t; unsigned char r, g, b, a; } Vtx16;
typedef struct DrawNode {
    struct DrawNode *next;
    unsigned char *tiles;
    Vtx16 v[4];
    uint16_t kind, texture, palette, combine;
    int mode, field54;
} DrawNode;
typedef struct { short flags, field2, width, height, draw_w, draw_h, storage, busy; } Texture;
typedef struct { short index, active, size, field6; } Handle;
typedef struct { uint32_t *dl; int f4, command_bytes, available, f10; } DrawBuffer;
typedef struct { uint32_t address; int available; } FramebufferSlot;
typedef char check_node[sizeof(DrawNode) == 0x58 ? 1 : -1];

/* Game symbols, resolved by the build script to their N64 addresses. */
extern DrawBuffer display_lists[];
extern FramebufferSlot field_80111FE0[];
extern DrawNode *draw_node_cursor;
extern volatile int display_list_index, D_8010BD0C, D_800EEC24, pending_framebuffer, D_802E7298;
extern uint32_t *D_802C18F0;
extern Texture textures[];
extern uint32_t texture_ptr[], field_802E73E0[];
extern Handle field_80290A00[];
extern int view_focal_length;
extern uint16_t draw_brightness_table[];
extern void (*field_8009F708[])(DrawNode *);
extern uint32_t D_8009A548[16];
extern uint32_t field_800A5E40[], field_800A5F10[];

void draw_begin_frame(void);
void draw_emit_textured_quad(DrawNode *);
void draw_emit_untextured_quad(DrawNode *);
void draw_emit_texture_rect(DrawNode *);
void draw_submit_by_texture(int key);
void draw_prepend_node(int key);
void draw_emit_buckets(void);
void display_submit_list(void);
void display_patch_graphics_task(int index);

/* Callees outside the emitted path. */
void display_request_schedule(void) {}
void draw_scale_node_rgb(DrawNode *n) { (void)n; abort(); }

#define RDRAM_BASE 0x80000000u
#define RDRAM_SIZE 0x00400000u
#define TEXTURES   0x80350000u
static uint8_t *const ram = (uint8_t *)RDRAM_BASE;

static void put_be_bytes(uint32_t address, const uint8_t *src, size_t n)
{
    /* Store big-endian bytes in the word-swapped layout: byte a lives at a ^ 3. */
    for (size_t i = 0; i < n; i++) ram[((address + i) ^ 3) - RDRAM_BASE] = src[i];
}

static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }

static void load_resident(const char *path)
{
    /* ROM 0x1000..0xB4FC0 is resident code and data at 0x80000400 (config/layout.tsv). */
    FILE *f = fopen(path, "rb");
    if (!f) { perror(path); exit(2); }
    static uint8_t rom[0xB4FC0];
    if (fread(rom, 1, sizeof rom, f) != sizeof rom) { fprintf(stderr, "short ROM\n"); exit(2); }
    fclose(f);
    for (uint32_t off = 0x1000; off < sizeof rom; off += 4)
        *(uint32_t *)(ram + 0x400 + off - 0x1000) = be32(rom + off);
}

/* Synthetic CI images and RGBA5551 palettes, written as console bytes. */
static void make_textures(void)
{
    uint8_t ci8[32 * 32], ci4[32 * 16], pal[512], pal2[512];
    for (int y = 0; y < 32; y++)
        for (int x = 0; x < 32; x++) {
            int checker = ((x >> 2) ^ (y >> 2)) & 1;
            ci8[y * 32 + x] = (uint8_t)(checker ? 16 + x * 7 : 200 + (y & 31));
        }
    for (int y = 0; y < 32; y++)
        for (int x = 0; x < 32; x += 2) {
            int a = ((x + y) >> 2) & 15, b = ((x + 1 + y) >> 2) & 15;
            ci4[y * 16 + x / 2] = (uint8_t)(a << 4 | b);
        }
    for (int i = 0; i < 256; i++) {
        int r = (i * 5) & 31, g = (i * 3 + 7) & 31, b = 31 - (i & 31);
        uint16_t c = (uint16_t)(r << 11 | g << 6 | b << 1 | (i != 0));
        pal[2 * i] = c >> 8;
        pal[2 * i + 1] = c & 0xFF;
        /* Second table: warm ramp, index 0 transparent as in the first. */
        uint16_t d = (uint16_t)(31 << 11 | ((i * 2) & 31) << 6 | ((i * 9) & 15) << 1 | (i != 0));
        pal2[2 * i] = d >> 8;
        pal2[2 * i + 1] = d & 0xFF;
    }
    put_be_bytes(TEXTURES, ci8, sizeof ci8);
    put_be_bytes(TEXTURES + 0x400, ci4, sizeof ci4);
    put_be_bytes(TEXTURES + 0x800, pal, sizeof pal);
    put_be_bytes(TEXTURES + 0xA00, pal2, sizeof pal2);
    /* Slot 0: CI8 32x32. Slot 1: CI4 32x32 (flags without the 8bpp bit). */
    textures[0] = (Texture){ 0x80, 0, 32, 32, 32, 32, 0, 0 };
    textures[1] = (Texture){ 0x00, 0, 32, 32, 32, 32, 0, 0 };
    texture_ptr[0] = TEXTURES;
    texture_ptr[1] = TEXTURES + 0x400;
    field_80290A00[0].index = 0;
    field_80290A00[1].index = 1;
    field_802E73E0[0] = TEXTURES + 0x800;
    field_802E73E0[1] = TEXTURES + 0xA00;
}

static DrawNode *node(int kind, int texture, int palette, int combine, int mode)
{
    DrawNode *n = draw_node_cursor;
    memset(n, 0, sizeof *n);
    n->kind = (uint16_t)kind;
    n->texture = (uint16_t)texture;
    n->palette = (uint16_t)palette;
    n->combine = (uint16_t)combine;
    n->mode = mode;
    return n;
}

static void quad(DrawNode *n, int x0, int y0, int x1, int y1, int z, int s1, int t1,
                 const unsigned char rgba[4][4])
{
    /* Screen pixels from center, y up. At z = 2 * near one pixel is two units. */
    const int xs[4] = { 2 * x0, 2 * x1, 2 * x1, 2 * x0 }, ys[4] = { 2 * y0, 2 * y0, 2 * y1, 2 * y1 };
    const int ss[4] = { 0, s1, s1, 0 }, ts[4] = { 0, 0, t1, t1 };
    for (int i = 0; i < 4; i++) {
        n->v[i] = (Vtx16){ (short)xs[i], (short)ys[i], (short)z, 0, (short)(ss[i] << 5),
                           (short)(ts[i] << 5), rgba[i][0], rgba[i][1], rgba[i][2], rgba[i][3] };
    }
}

/* Scene: two textured quads (CI8, CI4), a shaded untextured quad and a
 * texture rectangle, over the static clear. Every combiner and three of
 * the four render-mode cases in draw_state are exercised. */
static int scene(void)
{
    static const unsigned char white[4][4] = { {255,255,255,255}, {255,255,255,255}, {255,255,255,255}, {255,255,255,255} };
    static const unsigned char shade[4][4] = { {255,0,0,255}, {0,255,0,255}, {0,0,255,255}, {255,255,0,255} };
    int z = 2 * view_focal_length;
    DrawNode *n;

    n = node(1, 0xFFFF, 0, 2, 0x0C084000);   /* untextured, shaded */
    quad(n, -150, -100, -30, 20, z, 0, 0, shade);
    draw_submit_by_texture(900);

    n = node(0, 0, 0, 0, 0x0C084000);        /* CI8, combine 0 */
    quad(n, -10, -100, 90, 0, z, 31, 31, white);
    draw_submit_by_texture(800);

    n = node(0, 1, 1, 1, 0x00404240);        /* CI4, combine 1 */
    quad(n, 20, 10, 140, 110, z, 31, 31, white);
    draw_submit_by_texture(700);

    n = node(2, 0, 0, 1, 0x00484340);        /* texture rectangle, combine 1 (primitive) */
    n->v[0] = (Vtx16){ 40, 160, 0, 0, 0, 0, 255, 255, 255, 255 };   /* ul screen, tile ul, prim */
    n->v[1] = (Vtx16){ 104, 224, 0, 0, 32, 32, 0, 0, 0, 0 };        /* lr screen (64 px: wraps), tile lr + 1 */
    n->v[2] = (Vtx16){ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };              /* start s, t (texels) */
    n->v[3] = (Vtx16){ 0, 0, 0, 0, 1, 1, 0, 0, 0, 0 };              /* dsdx, dtdy = 1.0 */
    draw_prepend_node(600);
    return 4;
}

/* Convert host-native vertex fields to the word-swapped console layout. */
static void swap_vertices(DrawNode *first, int count)
{
    for (int k = 0; k < count; k++) {
        Vtx16 *v = first[k].v;
        for (int i = 0; i < 4; i++) {
            Vtx16 h = v[i];
            uint32_t *w = (uint32_t *)&v[i];
            w[0] = (uint32_t)(uint16_t)h.x << 16 | (uint16_t)h.y;
            w[1] = (uint32_t)(uint16_t)h.z << 16 | (uint16_t)h.pad;
            w[2] = (uint32_t)(uint16_t)h.s << 16 | (uint16_t)h.t;
            w[3] = (uint32_t)h.r << 24 | h.g << 16 | h.b << 8 | h.a;
        }
    }
}

int main(int argc, char **argv)
{
    const char *rom = NULL, *out = "rdram.bin", *task = "task.txt";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--rom") && i + 1 < argc) rom = argv[++i];
        else if (!strcmp(argv[i], "--out") && i + 1 < argc) out = argv[++i];
        else if (!strcmp(argv[i], "--task") && i + 1 < argc) task = argv[++i];
        else { fprintf(stderr, "usage: framegen [--rom z64] [--out rdram.bin] [--task task.txt]\n"); return 2; }
    }
    void *p = mmap((void *)RDRAM_BASE, 0x00800000, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if (p != (void *)RDRAM_BASE) { perror("mmap RDRAM"); return 3; }

    if (rom) {
        load_resident(rom);
    } else {
        /* Media-free stand-ins: each static list is a bare G_ENDDL. */
        field_800A5E40[0] = 0xB8000000; field_800A5E40[1] = 0;
        field_800A5F10[0] = 0xB8000000; field_800A5F10[1] = 0;
    }
    /* What display_setup_tasks establishes, without its OS calls. */
    for (int i = 0; i < 2; i++) {
        display_lists[i].dl = (uint32_t *)(0x80291C20u + i * 0x17800u);
        display_lists[i].available = 1;
        field_80111FE0[i].address = 0x80300000u + i * 0x25800u;
        field_80111FE0[i].available = 1;
    }
    display_list_index = D_8010BD0C = D_800EEC24 = D_802E7298 = -1;
    pending_framebuffer = 0;                 /* the framebuffer the scheduler claimed */
    view_focal_length = 128;           /* projection near plane; z = 256 maps 2 units to a pixel */
    draw_brightness_table[0] = 128;        /* no brightness pass */
    void (*saved[3])(DrawNode *);
    memcpy(saved, field_8009F708, sizeof saved);  /* the console's own pointers */
    field_8009F708[0] = draw_emit_textured_quad;
    field_8009F708[1] = draw_emit_untextured_quad;
    field_8009F708[2] = draw_emit_texture_rect;
    make_textures();

    draw_begin_frame();
    int slot = display_list_index;
    DrawNode *first = draw_node_cursor;
    int count = scene();
    draw_emit_buckets();
    memcpy(field_8009F708, saved, sizeof saved);  /* keep the image compiler-independent */
    /* The tail of actor_update (src/n64/resident/render/actor_update.c). */
    *D_802C18F0++ = 0xE9000000; *D_802C18F0++ = 0;
    *D_802C18F0++ = 0xB8000000; *D_802C18F0++ = 0;
    display_submit_list();
    display_patch_graphics_task(slot);
    swap_vertices(first, count);

    FILE *f = fopen(out, "wb");
    if (!f || fwrite(ram, 1, RDRAM_SIZE, f) != RDRAM_SIZE) { perror(out); return 4; }
    fclose(f);
    f = fopen(task, "w");
    if (!f) { perror(task); return 4; }
    for (int i = 0; i < 16; i++) fprintf(f, "%08X\n", D_8009A548[i]);
    fclose(f);
    printf("slot %d, %d bytes of commands at %08X\n", slot, display_lists[slot].command_bytes,
           D_8009A548[12]);
    return 0;
}
