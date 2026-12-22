# Aurora I · Night Signal

Extract the entire directory. Linux and Steam Deck use `./aurora`. On
Windows, run `aurora.exe` next to SDL3.dll. A Vulkan driver on Linux or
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
