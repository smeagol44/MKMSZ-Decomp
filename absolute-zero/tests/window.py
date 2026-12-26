"""Exercise the installed binary. Require actual frames, a GPU capture and every menu screen."""
from pathlib import Path
import struct
import subprocess
import sys

from pacing import analyze

exe = Path(sys.argv[1]).resolve()
out = Path(sys.argv[2])
out.mkdir(parents=True, exist_ok=True)
SCREENS = {"replays-empty", "player-yaml", "player-game", "player-traps", "player-common", "rom", "rom-drop", "rom-checking", "rom-refused", "main", "play", "options", "video", "video-textures",
           "audio", "controls", "binds", "binds-waiting", "gameplay", "splash", "pause", "pause-leave", "training", "two-players", "versus", "versus-select",
           "play-randomizer", "story", "story-saved", "story-settings", "story-character",
           "randomizer", "randomizer-new", "randomizer-rules", "randomizer-run", "randomizer-replace", "randomizer-map",
           "randomizer-settings", "extras", "soul", "soul-import", "soul-manage", "soul-example", "soul-member", "soul-delete",
           "archipelago", "archipelago-new", "archipelago-join", "archipelago-wait", "archipelago-plain", "archipelago-map", "archipelago-room",
           "archipelago-hints", "archipelago-ask", "archipelago-messages", "archipelago-sessions", "archipelago-session"}


def capture(png):
    data = png.read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n" or min(struct.unpack(">II", data[16:24])) < 360:
        raise RuntimeError(f"invalid GPU capture: {png.name}")
    return len(data)


for mode in ("overlay", "clean"):
    log, png = out / (mode + ".csv"), out / (mode + ".png")
    args = [str(exe), "--replay", "--fps", "60", "--log", str(log), "--capture", str(png)]
    if mode == "clean":
        args.extend(["--no-overlay", "--latest"])
    for path in (log, png):
        path.unlink(missing_ok=True)
    subprocess.run(args, check=True, timeout=60)
    analyze(log, replay=True)
    print(mode, capture(png), "PNG bytes")

# All menus, wide and in 4:3, with the lettering of the game and with the
# clear one. (The original text of the game doesn't change the menus.)
for size, text in (("1280x720", 1), ("1024x768", 1), ("1280x720", 2), ("1024x768", 2)):
    menus = out / ("menus" if (size, text) == ("1280x720", 1) else f"menus-{size}-{text}")
    menus.mkdir(exist_ok=True)
    for path in menus.glob("*.png"):
        path.unlink()
    subprocess.run([str(exe), "--menu-tour", str(menus), "--size", size, "--set", f"text={text}"], check=True, timeout=60)
    screens = sorted(menus.glob("*.png"))
    if {p.stem for p in screens} != SCREENS:
        raise RuntimeError(f"unexpected menu screens: {[p.stem for p in screens]}")
    if len({p.read_bytes() for p in screens}) != len(SCREENS):
        raise RuntimeError("two menu screens look the same")
    print(menus.name, *(f"{p.stem}={capture(p)}" for p in screens))
