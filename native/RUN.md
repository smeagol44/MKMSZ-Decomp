# Aurora I · Night Signal

Extract the entire directory. Linux and Steam Deck use `./aurora`. On
Windows, run `aurora.exe` next to SDL3.dll with the Visual C++ x64 runtime installed. A Vulkan driver on Linux or
D3D12/Vulkan on Windows is required. No console files are needed.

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
