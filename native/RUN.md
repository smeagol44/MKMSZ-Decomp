# Absolute Zero · Aurora III

## Play Temple practice

Extract the whole archive into a writable, executable folder. Leave the
SDL library next to the program. Use a Vulkan driver on Linux and D3D12
or Vulkan on Windows. Windows also needs the x64 Visual C++ runtime.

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

**A live ROM launch starts a sparring match.** Face the staff fighter,
hold guard through the opening attack, then release it and step in for a
kick. Land hits to interrupt the opponent. Watch the health bars, hit or
block feedback, and round score. At zero health the loser falls. After
52 ticks both fighters return at full health. Use F1 to hide diagnostics
without hiding the score. Add `--solo` for Aurora II's empty practice lane.

This is one stretch of Temple. Approach, attacks and damage use recovered
code. Sparring decisions, contact geometry, recoil, knockouts, camera and
round rules include host adaptations. No story progression, full enemy
AI, audio, specials, throws, pickups, menus or saves. XP here lasts only
for this session and unlocks no moves.

| Temple action | Keyboard | Gamepad (Xbox labels) |
|---|---|---|
| Walk, crouch, jump | Arrows | Left stick or D-pad |
| Directional jump | Up and a direction | Diagonal up |
| Run | Left Shift and direction | LB and direction |
| Turn around | C | Click right stick |
| Guard | Space | RB |
| High / low punch | A / Z | X / A |
| High / low kick | S / X | Y / B |
| Show or hide diagnostics | F1 | Start |
| Cycle cap, interpolation, fullscreen | F2, F3, F11 | Use keyboard |
| Quit | Escape | Back / View |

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

```sh
./aurora --rom "/path/to/MKMSZ.z64" --duel --verify
./aurora --rom "/path/to/MKMSZ.z64" --duel --replay --fps 60
./aurora --rom "/path/to/MKMSZ.z64" --duel --replay --fps 144 --no-overlay
./aurora --rom "/path/to/MKMSZ.z64" --solo --verify
```

Verification runs headless through scripted keyboard and pad events.
Each window replay lasts 31 seconds. Let it close on its own. For
backwards compatibility `--verify` and `--replay` without a mode select
solo when a ROM is supplied. The simulation receipts should agree at
different presentation rates. GPU output and scene call counts can vary.

| Mode | Ticks | Digest | Expected outcome |
|---|---:|---|---|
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
