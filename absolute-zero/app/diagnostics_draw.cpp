#include "draw.h"
#include "az_version.h"
#include <cstdarg>
#include <cstdio>

namespace {
struct Lines : std::vector<PanelLine> {
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((format(printf, 3, 4)))
#endif
    void add(Tone tone, const char *format, ...)
    {
        char text[160];
        va_list arguments;
        va_start(arguments, format);
        std::vsnprintf(text, sizeof text, format, arguments);
        va_end(arguments);
        push_back({tone, text});
    }
};
}

void draw_diagnostics(Canvas &c, const Frame &f)
{
    constexpr Tone text = Tone::Normal, mint = Tone::Accent, muted = Tone::Muted;
    const Point size = c.window();
    const bool duel = f.player && f.player->round;
    const bool small = (duel || f.stage) && size.x < 1150;
    const float top = f.stage ? 82 : small ? 8 + size.y/7 : 16;

    Lines timing;
    timing.add(mint, "%s", f.stage ? "ABSOLUTE ZERO" : duel ? "ABSOLUTE ZERO   /   III" : f.player ? "ABSOLUTE ZERO   /   II" : "NIGHT SIGNAL");
    timing.add(muted, "%s", AZ_VERSION);
    timing.add(muted, "Source %.12s", AZ_SOURCE_REVISION);
    timing.push_back({Tone::Gap, ""});
    timing.add(text, "%5.1f FPS   %5.2f ms mean", f.meter.fps, f.meter.mean_ms);
    if (!small) {
        timing.push_back({Tone::Plot, "", &f.meter});
        timing.add(muted, "Peak %5.2f ms   Cap %s", f.meter.peak_ms, f.cap ? std::to_string(f.cap).c_str() : "off");
        timing.add(text, "%s", c.backend());
    }
    c.panel("Timing", {16,top}, {0,0}, timing);

    Lines state;
    state.add(mint, "30 Hz   /   tick %llu", (unsigned long long)f.view.tick);
    if (!small) {
        state.add(text, "Alpha %.3f   %s", f.view.alpha, f.view.cut ? "CUT" : f.blend ? "BLEND" : "LATEST");
        state.add(text, "Late %llu   %s", (unsigned long long)f.late, f.pad ? "Pad + keys" : "Keyboard");
    }
    if (f.stage && !small) {
        const auto &s = *f.stage->state;
        state.add(text, "Bank %02X   Retry %d   XP %d", s.overlay, s.selector, s.xp);
        state.add(text, "X %d   Y %d", s.player.x, s.player.y);
        if (auto queue = f.stage->queue) {
            state.add(text, "%u quads  %u textures", queue->count, queue->textures);
            state.add(text, "%u blended  %u missing", queue->interpolated, queue->missing);
        } else state.add(text, "%u sprites  %u quads", f.stage->count, f.temple ? f.temple->count : 0);
    }
    if (f.player && !small) {
        const auto &p = *f.player;
        state.add(mint, "Action %03X   Pad %04X", p.action, p.buttons);
        state.add(text, "Phase %u/%u   Wait %u", p.timer, p.period, p.wait);
        state.add(text, "Stream 87 + %05X", p.cursor);
        state.add(text, "X %6.1f   Y %6.1f", f.view.x, f.view.y);
        state.add(text, "Strikes %u   Wall %u", p.hits_tested, p.contacts);
        if (duel) {
            state.add(mint, "Opponent %03X   Wait %u", p.opponent.action, p.opponent.wait);
            state.add(text, "Hits %u/%u   Blocks %u/%u", p.hits[0], p.hits[1], p.guards[0], p.guards[1]);
            state.add(text, "Live %u   Released %u", p.processes, p.retirements);
            state.add(text, "Handoffs %u", p.switches);
            state.add(text, "Palette refs %u", p.references);
            state.add(text, "XP %u    Tier %u", p.xp, p.tier);
        } else state.add(text, "Temple    %u quads", f.temple->count);
    }
    state.add(muted, "Trace  %08X", unsigned(f.digest));
    c.panel("State", {size.x-16,top}, {1,0}, state);

    Lines controls;
    if (f.can_drop) controls.add(mint, "Drop your MKMSZ.z64 here to play");
    if (f.player || f.stage) {
        if (f.pad) {
            controls.add(text, "Stick / D-pad  Move     X/A  Punch     Y/B  Kick");
            controls.add(muted, "LB  Run    RB  Block    LT  Turn    Start  %s", f.front ? "Pause" : "HUD");
            if (f.stage) controls.add(text, "RT  Use     Back  Inventory");
        } else {
            controls.add(text, "Arrows  Move     A/Z  Punch     S/X  Kick     C  Turn");
            controls.add(muted, "Shift  Run    Space  Block    F1  HUD    Esc  %s", f.front ? "Pause" : "Quit");
            if (f.stage) controls.add(text, "D  Use    I  Inventory%s", f.front ? "" : "    R  Restart");
        }
    } else if (f.pad) {
        controls.add(text, "Stick / D-pad  Move     A  Flash     X  Warp");
        controls.add(muted, "Start  HUD    RB  Cap    LB  Blend    Back  Quit");
    } else {
        controls.add(text, "Arrows  Move      Space  Flash      X  Warp");
        controls.add(muted, "F1 HUD   F2 Cap   F3 Blend   F11 Fullscreen   Esc Quit");
    }
    c.panel("Controls", {size.x*.5f,size.y-14}, {.5f,1}, controls);
}
