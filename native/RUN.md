# Absolute Zero · Aurora V

## Play the campaign

Extract the whole archive into a writable, executable folder. Leave the
SDL library next to the program. Use a Vulkan driver on Linux or Windows. Windows also needs the x64 Visual C++ runtime.

Supply your own clean, big-endian **USA Rev. 0** cartridge image (16 MiB).
The program checks every byte against the revision digest before decoding
and opens the file read-only. No ROM, textures or game media are included.

* On Linux run `./aurora --rom "/path/to/MKMSZ.z64"`.
* In Windows PowerShell run `.\aurora.exe --rom "D:\Games\MKMSZ.z64"`.
  You can also drag the image onto the executable.
* On Steam Deck extract the Steam Runtime build in Desktop Mode. Put
  `MKMSZ.z64` beside `aurora` or specify the file with `--rom` and an
  absolute path. Add the executable as a non-Steam game, set “Start In”
  to its directory, choose a gamepad layout and leave Proton off.
* A plain launch looks for **MKMSZ.z64** beside the executable. If
  missing, Night Signal opens. Drop your image into that window to switch
  to Temple. With command-line options always pass the image explicitly.


A live ROM launch starts at the Temple entrance. For a clean view, press
F1 or pass `--no-overlay`. Sound starts automatically. Use `--mute` for
silent play. Windows now tries Vulkan first unless a driver was selected.
If necessary launch with `--gpu vulkan` to prevent Direct3D 12 fallback.
The reported Windows duel crash on D3D12 is still under investigation.
`--gpu d3d12` is for deliberate comparison on Windows.

| Campaign action | Keyboard | Gamepad (Xbox labels) |
|---|---|---|
| Walk, crouch, jump | Arrows | Left stick or D-pad |
| Directional jump | Up and a direction | Diagonal up |
| Run | Left Shift and direction | LB and direction |
| Turn around | C | Click right stick |
| Guard | Space | RB |
| High / low punch | A / Z | X / A |
| High / low kick | S / X | Y / B |
| Interact / use selected item | D | Click left stick |
| Inventory | I | Back / View |
| Show or hide diagnostics | F1 | Start |
| Cycle cap, interpolation, fullscreen | F2, F3, F11 | Use keyboard |
| Restart from launch point | R | Low punch on the end screen |
| Quit | Escape | System close |

### First playthrough

1. Wait through the opening encounter (about eight seconds). Go right.
   Guard, turn to face anyone behind you and jump past the falling columns.
   Jump to the overhead bar, then leave it to the right and drop to the
   lower floor. This descent is intentional.
2. Go left through the lower gates. Fight to earn XP. Once you unlock
   Ice Blast, tap down, forward, low punch in sequence. Forward depends
   on facing. Watch the blue meter. Open inventory while standing still,
   move up or down, use D or left stick click for herbs. After unlocking
   a power, use Run to switch pages and left/right to browse powers.
   Close with Inventory.
3. Wait for the gate and Scorpion's entrance. Win the fight. After the
   finish window, go to the far left, face left and use Interact at the
   map. Watch the shaft open.
4. Return right to the rope (near X −3456). Climb up for about 23 seconds
   and jump right at the top. Use D or click the left stick to confirm
   each prompt. Continue through Wind, Earth, Water and Fire. Play stays
   live beyond Fire. Prison, Bridge and Fortress have much less testing.
   Death uses the current retry point. Returning to the title ends this
   session. Restart with R or low punch.

### Save and continue

When asked to save, confirm Yes with D or click the left stick. To skip,
press Down then confirm. Confirm the following panel too. Relaunch with
`--rom "/path/to/MKMSZ.z64" --continue` to load the latest stage save.
R restarts at the launch point, including a new read in continue mode.
Retry points within a level last only for the session.

Keep a backup of `campaign.sav` before experimenting. Practice starts
share this file if you choose Yes. It is in the SDL preferences directory,
usually `~/.local/share/AbsoluteZero/Aurora/` on Linux and Deck or
`%APPDATA%\AbsoluteZero\Aurora\` on Windows. The game stores up to 14
records in one file. There is no title menu or slot picker. If continue
fails, keep a copy of the file and start fresh without that option.

### Jump to a stage

For a shorter session add `--checkpoint N`. Use 0 for the opening, 1 for
the upper level, 2 for the lower level, 3 for Scorpion, 4 after the fight
or 5 for the shaft. Use e.g. `--stage wind --checkpoint 2` to begin
elsewhere. Maximum checkpoint numbers are temple 5, wind 9, earth 8,
water 6, fire 5, prison 10, bridge 10 and fortress 9. On Water 4 move
left to get going. Direct starts give fresh inventory and preset XP.
For fresh play choose `--difficulty N` (0 through 4, default 2).
Try 0 for easier fights.

### Earlier practice modes

Use `--temple` to select the original Aurora IV live regression, with
its earlier drawing and audio policies and a stop at Wind. This accepts
`--checkpoint 0` through `--checkpoint 5` and `--difficulty 0` through
`--difficulty 4`. For normal play omit `--temple`. An explicit
`--stage temple` uses the new campaign and can progress to Wind and save.

Add `--duel` for the Aurora III sparring opponent or `--solo` for the
Aurora II movement room. Back exits practice. These modes retain their
own limited behavior and do not run the stage or its audio.

Try a jump past the opponent, turn, and attack as you land. Compare a
guarded kick with an unguarded one. Try losing a round, then win one.
Between rounds the release counter should advance by two, the live count
stay at two and the palette reference count return to four.

In solo mode try walking both ways, turning, running left into the wall and jumping
against it. Watch the X position stop and the wall count increase. Crouch
and try each attack, then try an attack just after takeoff. The action,
stream cursor, strike count and image should change. Check that releasing
the controls, disconnecting the pad or switching focus clears held input.
Check for missing surfaces, incorrect facing, animation hangs and clipping.
On Deck check both modes, scaling, suspend and resume.

## Check the recovered engine

Use your own path and substitute `.\aurora.exe` in PowerShell.

For a quick visual pass use the accelerated, silent tour. The full
campaign replay lasts about 21 minutes and closes at Prison entry.
It uses the reference recording's sound randomness policy. In live play
audio shares the original random stream, so enemy decisions will vary.
Reference runs never read or change your campaign save. The separate
Temple regression stops at Wind. On Linux or Deck check that the audio
driver list includes ALSA, PulseAudio or PipeWire. Test actual sound
during play as well.

```sh
./aurora --check-audio
./aurora --rom "/path/to/MKMSZ.z64" --tour --fps 0
./aurora --rom "/path/to/MKMSZ.z64" --campaign --verify
./aurora --rom "/path/to/MKMSZ.z64" --campaign --replay --fps 144
./aurora --rom "/path/to/MKMSZ.z64" --temple --verify
./aurora --rom "/path/to/MKMSZ.z64" --temple --replay --fps 120
./aurora --rom "/path/to/MKMSZ.z64" --duel --verify
./aurora --rom "/path/to/MKMSZ.z64" --duel --replay --fps 60
./aurora --rom "/path/to/MKMSZ.z64" --duel --replay --fps 144 --no-overlay
./aurora --rom "/path/to/MKMSZ.z64" --solo --verify
```

Verification runs headless. The Temple check also exercises keyboard
and pad mappings and renders audio offline. The Temple window replay feeds the
reference inputs to the engine for about 149 seconds. Practice replays
last 31 seconds. Let them close on their own. For
backwards compatibility `--verify` and `--replay` without a mode select
solo when a ROM is supplied. The simulation receipts should agree at
different presentation rates. GPU output and scene call counts can vary.

| Mode | Ticks | Digest | Expected outcome |
|---|---:|---|---|
| Campaign | 37,376 | `7dc16d36` | Prison entry, 1,589 XP, zero missing texture bindings |
| Temple | 4,461 | `b1087c80` | Exit at step 4,381, zero sprite decode misses |
| Duel | 930 | `6d82f43a` | Round 3, score 1–1, hits 5/12, guards 1/1, 446 decodes, 1,200 handoffs |
| Solo | 930 | `f33831c0` | 72 strike checks, 10 wall contacts, 289 decodes |

On failure, send the OS, GPU and driver, refresh rate and limiter, input
device, build name, command (omit private paths), observed action/tick and
final console lines. Do not attach game data or screenshots. Capture and
CSV logging are available only in the separate media-free mode.

## Night Signal · Aurora I device test

Launch without an image using `./aurora --fps 120` or `.\aurora.exe --fps 120`.

| Action | Keyboard | SDL gamepad |
|---|---|---|
| Move | Arrows | Left stick or D-pad |
| White flash, toggle beacon color | Hold Space | Hold A / south |
| Warp | X | X / west |
| Diagnostics | F1 | Start |
| Cycle presentation cap | F2 | Right shoulder |
| Toggle interpolation | F3 | Left shoulder |
| Fullscreen | F11 | Use the system window controls |
| Save and quit | Escape | Back |

Interactive launches without arguments save cap, interpolation, overlay
and fullscreen in the user's SDL preferences (AbsoluteZero/Aurora).
Command-line runs use defaults and leave these preferences alone.

From a terminal, run the following in a writable directory. Substitute
`.\aurora.exe` on Windows. Keep the PNG capture separate from timing runs.

```sh
./aurora --replay --fps 60 --log 60.csv
./aurora --replay --fps 120 --log 120.csv
./aurora --replay --fps 144 --log 144.csv
./aurora --replay --fps 240 --log 240.csv
./aurora --replay --no-overlay --latest --capture signal.png
```

Each replay lasts three seconds. Expect 90 ticks, zero late inputs and
digest `a7755c63`. Check the reported submit rate separately. A target cap
does not guarantee that many frames reach the display. Try `--compact`
(640 × 360), or `--fps 0` to remove the cap. The default is 1280 × 720
with a 120 FPS cap. For live input with logging use `./aurora --log live.csv`.

## Device record

Record OS, GPU, driver, display refresh and frame limiter, input device,
connection, selected cap, fullscreen state and command. Move and flash,
warp across the scene, unplug and reconnect the pad while holding a
direction, resize, minimize and restore. Movement should stop on removal,
a warp should snap, and a held flash should be immediate on the latched
tick. Change settings without arguments, exit normally and reopen to check
persistence. On Deck also check Steam Input in Gaming Mode and resume from
sleep. Repeat with the overlay hidden.

For physical latency, center the beacon. Record the physical switch
indicator and the center of the display in one high-speed camera view
(preferably 240 FPS or faster). Use an LED synchronized with contact
closure where available. Count camera frames from closure to the first
white flash, then multiply by 1000 divided by camera FPS. Report the
device, method, camera rate, sample count, median, range and p95 over
at least 20 spaced presses. Flag any mechanical proxy or rolling-shutter
uncertainty. Keep keyboard and pad results separate. No pass threshold
is set. A CSV submission time alone cannot measure this.
