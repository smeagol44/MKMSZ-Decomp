# Atlas II · Identity

[Play](../../../absolute-zero/RUN.md) · [Build and package](../../../absolute-zero/README.md)

The native program is now the application **Absolute Zero**, built on the
**Byward Engine**. Aurora stays the name of the development campaigns. The
campaign started from merged `3de8e4e`. It changes no N64 source, lifter,
interpreter or verification code, and gives no matching or semantic credit.
The owner reports that Sagat finished Aurora V to 100%, with every boss
and stage. No recording of that playthrough is part of this repository.

## What the player sees

1. **First launch.** "Drop your ROM here", with Browse. The keyboard and
   mouse get the desktop's file dialog. A gamepad gets a file list inside the
   program, which also steps in when the desktop offers no dialog.
2. **Check.** Every byte is compared with the USA Rev. 0 digest. A refusal
   says what is wrong: missing, a folder, a ZIP, wrong size, another byte
   order, another version or another game. The path is remembered, never the
   contents.
3. **Main menu.** Play, Options, Exit. Play asks Continue or New game only
   when a save exists, and names its stage.
4. **Splash.** The Byward mark alone, centered on black, fades in and out.
   The game loads while the mark stands still. Once it has loaded, any key
   ends the splash early.
5. **Pause.** Escape or Start holds the simulation, its clock and the sound.
   Resume, Controls, Options and Main menu. Leaving asks first.

Later launches go to the main menu. If the remembered image is missing or
no longer passes the check, the ROM screen returns and says why.

## Decisions to review

* **Same options everywhere.** [One table](../../../absolute-zero/app/settings.c)
  describes every option. The main menu, the pause menu and `settings.ini`
  all read it, so a new option is one row and its effect. Unknown lines in
  the file survive, damaged values fall back to their default.
* **Saves move by copying.** Files now live in `AbsoluteZero` instead of
  `AbsoluteZero/Aurora`. The first launch copies `campaign.sav` once and
  reads the old preferences. Nothing ever writes to the old folder. If the
  copy fails, no game starts and no file is written, because a new save would
  hide the earlier ones. The main menu says so, and Play tries again and shows
  the saves once it works. A `--rom` launch stops with the reason. An older
  build does not see saves made afterwards. The record format is unchanged.
* **One data folder.** The settings and the game get the same path from one
  owner. Replays and other reference runs get none.
* **Two controls differ after a menu launch.** Start pauses, where it used to
  toggle the diagnostics (still on F1). R does not restart, because one key
  press threw away the session. Launches with `--rom` keep both.
* **The command line is unchanged** when a ROM is given: same modes, same
  receipts, no menus. Launches without one open the application, except
  `--replay`, `--log` and `--capture`, which have always meant Night Signal.
  `--night-signal` opens it for live use. It no longer stores preferences.
* **The executable is `absolute-zero`.** Build folders, CMake options and
  environment variables keep `aurora`, so existing build and lifter commands
  still work.
* **New dependencies.** [NanoSVG](https://github.com/memononen/nanosvg)
  (zlib) draws the official marks at the exact size needed, and
  [Barlow](https://github.com/jpt/barlow) (SIL OFL) is the menu typeface.
  Both are pinned or vendored and their licenses ship in every package.
* **The AppImage runtime contains libfuse (LGPL 2.1).** It is the unmodified
  release binary, a separate program in front of the package. Each AppImage
  carries [its notices](../../../absolute-zero/package/licenses/AppImage-runtime.txt)
  and the LGPL text. Next to each one CI publishes
  `AppImage-runtime-source.tar` with the runtime's source, its libfuse change
  and build scripts, libfuse and squashfuse, all pinned by digest. Anyone who
  passes an AppImage on should pass that file on too.

The two SVGs in [native/assets](../../../absolute-zero/assets) are the supplied
files, byte for byte. Window icon, Windows `.ico`, AppImage icon and desktop
entry are drawn from the Absolute Zero mark during the build. The Byward
mark appears on the splash only.

## Packages

[The native workflow](../../../.github/workflows/native.yml) produces an
AppImage for Linux (built on Ubuntu 22.04), an AppImage for Steam Deck (built
in the Steam Linux Runtime 3 SDK) and a Windows x64 ZIP that needs no Visual
C++ runtime. The `.tar.gz` archives remain. Each job starts the packaged
program, runs Night Signal with its digest and takes a picture of all twelve
menu screens through the GPU path. [An explicit list](../../../absolute-zero/package/contents.py)
of files stops a build that holds anything else.

## Verification

Private runs used the installed Linux build and the owner's image. Nothing
from them is in Git.

| Check | Result |
|---|---|
| CTest, 19 tests, three of them new | pass |
| `--campaign --verify` | `7dc16d36` at 37,376 ticks, 0 mismatches |
| `--temple --verify` | `b1087c80`, exit 4,381 |
| `--duel --verify`, `--solo --verify` | `6d82f43a`, `f33831c0` |
| `--tour` through `launch.py --installed`, existing save untouched | pass |
| Night Signal replay | `a7755c63`, 0 late inputs |
| First launch to game, pause, options, return to menu, exit, second launch, image removed | pass, scripted under X11 |
| AppImage through FUSE: finds the image next to it, copies an older save, continues from it | pass |
| Damaged save | notice shown, file unchanged |
| Copy of the earlier save blocked, then possible | no game and no files until it works, then Continue, originals byte-identical |

The new tests need no media. [frontend.c](../../../absolute-zero/tests/frontend.c)
drives every screen, the settings file, the copy of earlier saves with its
failure and a later save, and the refusals.
[shell.c](../../../absolute-zero/tests/shell.c) plays the event loop with a virtual
gamepad, including a launch whose earlier save can't be copied. [icons.py](../../../absolute-zero/tests/icons.py) reads the icon files.

## Limits

* The menus ran on software Vulkan (llvmpipe, and what CI runners offer). No
  physical GPU, display, gamepad, sound device or Steam Deck was used, and
  dropping a file was tested with synthetic events only.
* The Steam Deck package was started in Steam Linux Runtime containers, not
  on a Deck. Gaming Mode, Steam Input and suspend are open.
* The Windows program is unsigned. CI starts it on Windows Server.
* CI artifacts expire and need a GitHub account. There are no releases yet.
* The story, title and credits of the original game are still not shown.
  The main menu is the application's own.

Atlas III can separate the Byward Engine from the application. The line it
can follow is `Front` and `Shell` on one side, and `Play` on the other.
