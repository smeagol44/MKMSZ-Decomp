/* Headless cadence logger for the mupen64plus core. See docs/campaigns/prism/prism2.md.
 * With --fight it logs the player and the nearest enemy (docs/campaigns/sigma/sigma4.md).
 *
 * One file serves as front end, video plugin and input plugin. The video
 * plugin draws nothing. At every vertical interrupt it copies a few words of
 * RDRAM to a CSV line, before the game's own retrace callback runs. It never
 * writes guest memory. No ROM data, frame or audio is stored.
 *
 *   gcc -O2 -rdynamic -I/usr/include/mupen64plus tools/runtime/cadence.c -o cadence -ldl
 *
 * Needs libmupen64plus2, mupen64plus-rsp-hle, mupen64plus-data and
 * libmupen64plus-dev. CADENCE_CONFIG names an empty scratch directory. The
 * core models neither drawing time nor real CPU cost: --cpo sets the cycles
 * charged per instruction and is a sensitivity knob, not a calibration.
 */
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <m64p_common.h>
#include <m64p_config.h>
#include <m64p_frontend.h>
#include <m64p_plugin.h>
#include <m64p_types.h>

static unsigned char *ram;
static unsigned *interrupts;
static unsigned vi, limit;
static FILE *log_file;
static ptr_CoreDoCommand command;
static int fight;

/* Pad script: each entry holds a button word from its retrace onward. */
static struct { unsigned at, buttons; } script[4096];
static int scripted;

#define OFFSET(a) ((a) & 0x7FFFFF)
static unsigned word(unsigned a) { return *(unsigned *)(ram + OFFSET(a)); }
static int half(unsigned a) { return *(short *)(ram + (OFFSET(a) ^ 2)); }

static void sample(void)
{
    unsigned player = word(0x802E73DC), control = word(0x802C1AC0);
    int live = player >= 0x80000400 && player < 0x80700000;
    int owned = control >= 0x80000400 && control < 0x80700000;

    fprintf(log_file, "%u,%d,%d,%d,%d,%d,%u,%d,%u,%d,%d,%d,%d,%d,%d,%d,%d\n", vi,
            half(0x802ECD44), half(0x802ECE2C), half(0x802ECE18),
            (int)word(0x8009A910), half(0x8009AFF6), word(0x8009AFF8), (int)word(0x8009A9D0),
            word(0x802C0CE8), live ? (int)word(player + 0x2C) : 0,
            live ? (int)word(player + 0x30) : 0, live ? (int)word(player + 0x34) : 0,
            live ? (int)word(player + 0x14) : 0, live ? (int)word(player + 0x18) : 0,
            owned ? half(control + 0x6AA) : -1, half(0x802E823A) & 0xFFFF,
            live && owned ? (int)(word(control + 0x6E4) - word(player + 0x98)) : 0);
}

static int guest(unsigned a) { return a >= 0x80000400 && a < 0x80700000; }

/* One fighter: controller, kind, type, position, velocity, flip, action, health,
 * wait, blocked, process entry, then pose and stream as offsets in its bank. */
static void fighter(unsigned control)
{
    unsigned actor = guest(control) ? word(control + 0x6E0) : 0, base, bounds;

    if (!guest(actor)) {
        fprintf(log_file, ",,,,,,,,,,,,,,");
        return;
    }
    base = word(actor + 0x98);
    bounds = word(actor + 0x7C);
    fprintf(log_file, ",%08x,%d,%x,%d,%d,%d,%d,%d,%x,%d,%d,%x,%d,%d", control, half(actor + 0x78),
            half(control + 0x6D8) & 0xFFFF, (int)word(actor + 0x2C), (int)word(actor + 0x30),
            (int)word(actor + 0x14), (int)word(actor + 0x18), (word(actor + 0x8C) & 0x10) != 0,
            half(control + 0x6AA) & 0xFFFF, half(control + 0x654), half(control + 0x6DA),
            word(control + 8), guest(bounds) ? (int)(word(bounds) - base) : -1,
            (int)(word(control + 0x6E4) - base));
}

static void sample_fight(void)
{
    fprintf(log_file, "%u,%d,%d,%d,%d,%d,%04x", vi, half(0x802ECD44), half(0x802ECE2C),
            half(0x802ECE18), (int)word(0x8009A910), (int)word(0x8009A9D0), half(0x802E823A) & 0xFFFF);
    fighter(word(0x802C1AC0));
    fighter(word(0x802ECD90));                  /* nearest enemy */
    fputc('\n', log_file);
}

/* Video plugin. */
EXPORT int CALL InitiateGFX(GFX_INFO info) { ram = info.RDRAM; interrupts = info.MI_INTR_REG; return 1; }
EXPORT int CALL RomOpen(void) { return 1; }
EXPORT void CALL RomClosed(void) { }
/* Drawing completes at once. The core then schedules the display-processor interrupt. */
EXPORT void CALL ProcessDList(void) { *interrupts |= 0x20; }
EXPORT void CALL ProcessRDPList(void) { }
EXPORT void CALL ShowCFB(void) { }
EXPORT void CALL ChangeWindow(void) { }
EXPORT void CALL MoveScreen(int x, int y) { (void)x; (void)y; }
EXPORT void CALL ViStatusChanged(void) { }
EXPORT void CALL ViWidthChanged(void) { }
EXPORT void CALL ReadScreen2(void *d, int *w, int *h, int f) { (void)d; (void)f; *w = *h = 0; }
EXPORT void CALL SetRenderingCallback(void (*f)(int)) { (void)f; }
EXPORT void CALL ResizeVideoOutput(int w, int h) { (void)w; (void)h; }
EXPORT void CALL FBRead(unsigned a) { (void)a; }
EXPORT void CALL FBWrite(unsigned a, unsigned s) { (void)a; (void)s; }
EXPORT void CALL FBGetFrameBufferInfo(void *p) { (void)p; }
EXPORT void CALL UpdateScreen(void)
{
    if (fight) sample_fight();
    else sample();
    if (++vi == limit) command(M64CMD_STOP, 0, NULL);
}

/* Input plugin. */
EXPORT void CALL InitiateControllers(CONTROL_INFO info)
{
    info.Controls[0].Present = 1;
    info.Controls[0].Plugin = PLUGIN_NONE;
}
EXPORT void CALL GetKeys(int port, BUTTONS *keys)
{
    int i;
    keys->Value = 0;
    if (port) return;
    for (i = 0; i < scripted && script[i].at <= vi; i++) keys->Value = script[i].buttons;
}
EXPORT void CALL ControllerCommand(int p, unsigned char *c) { (void)p; (void)c; }
EXPORT void CALL ReadController(int p, unsigned char *c) { (void)p; (void)c; }
EXPORT void CALL SDL_KeyDown(int m, int s) { (void)m; (void)s; }
EXPORT void CALL SDL_KeyUp(int m, int s) { (void)m; (void)s; }

/* Common plugin entry points. The type follows the order of attachment. */
static m64p_plugin_type kind = M64PLUGIN_GFX;
EXPORT m64p_error CALL PluginStartup(m64p_dynlib_handle h, void *c, void (*d)(void *, int, const char *))
{ (void)h; (void)c; (void)d; return M64ERR_SUCCESS; }
EXPORT m64p_error CALL PluginShutdown(void) { return M64ERR_SUCCESS; }
EXPORT m64p_error CALL PluginGetVersion(m64p_plugin_type *t, int *v, int *a, const char **n, int *c)
{
    if (t) *t = kind;
    if (v) *v = 0x020500;
    if (a) *a = kind == M64PLUGIN_GFX ? 0x020500 : 0x020100;
    if (n) *n = "cadence logger";
    if (c) *c = 0;
    return M64ERR_SUCCESS;
}

static void debug(void *context, int level, const char *message)
{
    (void)context;
    if (level <= M64MSG_WARNING) fprintf(stderr, "core: %s\n", message);
}

static void check(m64p_error error, const char *what)
{
    if (error == M64ERR_SUCCESS) return;
    fprintf(stderr, "%s failed: %d\n", what, error);
    exit(1);
}

int main(int argc, char **argv)
{
    void *core, *rsp, *self = dlopen(NULL, RTLD_NOW);
    ptr_CoreStartup startup;
    ptr_CoreAttachPlugin attach;
    ptr_PluginStartup start_rsp;
    ptr_ConfigOpenSection open_section;
    ptr_ConfigSetParameter set;
    m64p_handle section;
    unsigned char *image;
    int size, no_limit = 0, emulator, i;
    FILE *f;

    if (argc < 6) {
        fprintf(stderr, "usage: %s CORE.so RSP.so ROM.z64 RETRACES LOG.csv [--fight] [--cpo N] [RETRACE:BUTTONS ...]\n",
                argv[0]);
        return 2;
    }
    if (!(core = dlopen(argv[1], RTLD_NOW | RTLD_GLOBAL)) || !(rsp = dlopen(argv[2], RTLD_NOW))) {
        fprintf(stderr, "%s\n", dlerror());
        return 1;
    }
    startup = (ptr_CoreStartup)dlsym(core, "CoreStartup");
    command = (ptr_CoreDoCommand)dlsym(core, "CoreDoCommand");
    attach = (ptr_CoreAttachPlugin)dlsym(core, "CoreAttachPlugin");
    open_section = (ptr_ConfigOpenSection)dlsym(core, "ConfigOpenSection");
    set = (ptr_ConfigSetParameter)dlsym(core, "ConfigSetParameter");
    start_rsp = (ptr_PluginStartup)dlsym(rsp, "PluginStartup");

    limit = (unsigned)atoi(argv[4]);
    if (!(log_file = fopen(argv[5], "w"))) return 1;
    for (i = 6; i < argc; i++) fight |= !strcmp(argv[i], "--fight");
    if (fight) {
        fprintf(log_file, "frame,extra,mode,state,stage,draw,random");
        for (i = 0; i < 2; i++)
            fprintf(log_file, ",%1$c_controller,%1$c_kind,%1$c_type,%1$c_x,%1$c_y,%1$c_vx,%1$c_vy,"
                              "%1$c_flip,%1$c_action,%1$c_hp,%1$c_wait,%1$c_entry,%1$c_image,%1$c_stream",
                    "pe"[i]);
        fputc('\n', log_file);
    } else {
        fprintf(log_file, "frame,extra,mode,state,stage,demo,demo_index,draw,clock,"
                          "x,y,z,vx,vy,action,random,stream\n");
    }
    check(startup(0x020001, getenv("CADENCE_CONFIG"), NULL, NULL, debug, NULL, NULL), "startup");
    check(open_section("Core", &section), "configuration");
    emulator = 0;                       /* pure interpreter */
    set(section, "R4300Emulator", M64TYPE_INT, &emulator);
    i = 1;
    set(section, "NoCompiledJump", M64TYPE_BOOL, &i);
    set(section, "RandomizeInterrupt", M64TYPE_BOOL, &no_limit);
    for (i = 6; i < argc; i++) {
        int cycles;
        if (!strcmp(argv[i], "--cpo") && i + 1 < argc) {
            cycles = atoi(argv[++i]);
            set(section, "CountPerOp", M64TYPE_INT, &cycles);
        } else if (sscanf(argv[i], "%u:%x", &script[scripted].at, &script[scripted].buttons) == 2) {
            scripted++;
        }
    }
    if (!(f = fopen(argv[3], "rb"))) return 1;
    fseek(f, 0, SEEK_END);
    size = (int)ftell(f);
    rewind(f);
    image = malloc(size);
    if (!image || fread(image, 1, size, f) != (size_t)size) return 1;
    fclose(f);
    check(command(M64CMD_ROM_OPEN, size, image), "ROM open");
    free(image);

    check(attach(M64PLUGIN_GFX, self), "video plugin");
    kind = M64PLUGIN_INPUT;
    check(attach(M64PLUGIN_INPUT, self), "input plugin");
    check(start_rsp(core, NULL, debug), "RSP start");
    check(attach(M64PLUGIN_RSP, rsp), "RSP plugin");
    command(M64CMD_CORE_STATE_SET, M64CORE_SPEED_LIMITER, &no_limit);
    check(command(M64CMD_EXECUTE, 0, NULL), "execution");
    fclose(log_file);
    return 0;
}
