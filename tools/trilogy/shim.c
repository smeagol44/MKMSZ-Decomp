/* The plugins that lab.py runs the Trilogy with. The video plugin draws
 * nothing and calls back at every vertical interrupt, the input plugin hands
 * the pads over. Both live in this one library, which the core attaches twice.
 *
 *   cc -O2 -shared -fPIC -I/usr/include/mupen64plus shim.c -o shim.so
 */
#include <string.h>

#include <m64p_common.h>
#include <m64p_plugin.h>
#include <m64p_types.h>

EXPORT unsigned char *lab_ram;
EXPORT void (*lab_step)(void);
EXPORT unsigned lab_pad[2];
static unsigned *interrupts;

EXPORT int CALL InitiateGFX(GFX_INFO info) { lab_ram = info.RDRAM; interrupts = info.MI_INTR_REG; return 1; }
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
EXPORT void CALL UpdateScreen(void) { if (lab_step) lab_step(); }

EXPORT void CALL InitiateControllers(CONTROL_INFO info)
{
    for (int i = 0; i < 2; ++i) {
        info.Controls[i].Present = 1;
        info.Controls[i].Plugin = PLUGIN_NONE;
    }
}
EXPORT void CALL GetKeys(int port, BUTTONS *keys) { keys->Value = port < 2 ? lab_pad[port] : 0; }
EXPORT void CALL ControllerCommand(int p, unsigned char *c) { (void)p; (void)c; }
EXPORT void CALL ReadController(int p, unsigned char *c) { (void)p; (void)c; }
EXPORT void CALL SDL_KeyDown(int m, int s) { (void)m; (void)s; }
EXPORT void CALL SDL_KeyUp(int m, int s) { (void)m; (void)s; }

/* The core asks for the type while it attaches: first for video. */
EXPORT int lab_kind = M64PLUGIN_GFX;
EXPORT m64p_error CALL PluginStartup(m64p_dynlib_handle h, void *c, void (*d)(void *, int, const char *))
{ (void)h; (void)c; (void)d; return M64ERR_SUCCESS; }
EXPORT m64p_error CALL PluginShutdown(void) { return M64ERR_SUCCESS; }
EXPORT m64p_error CALL PluginGetVersion(m64p_plugin_type *t, int *v, int *a, const char **n, int *c)
{
    if (t) *t = (m64p_plugin_type)lab_kind;
    if (v) *v = 0x020500;
    if (a) *a = lab_kind == M64PLUGIN_GFX ? 0x020500 : 0x020100;
    if (n) *n = "trilogy lab";
    if (c) *c = 0;
    return M64ERR_SUCCESS;
}
