# Watching the controller pool in BizHawk

**What you can reproduce today** is the game putting dozens of jobs aside
and returning them when you close inventory. We have also tested what happens
if a delayed Start release gets through after isolation. We have **no
confirmed way to force that timing with a gamepad**. Please keep a negative
result too. [The lifecycle report](omega11-lifetime.md) separates ordinary
input, CPU replay and deliberately altered emulator RAM.

## First run

1. Start an unmodified USA Rev 0 .z64 in BizHawk. Use the default controls
   and one pad. The reference run uses BizHawk 2.11.1 with Ares64.
2. Save [controller_pool.lua](../../../../tools/bizhawk/controller_pool.lua) as a
   plain text file using GitHub's Raw or Download button. Open **Tools →
   Lua Console**, open the script and check for the “Watching USA Rev 0”
   message. It verifies the ROM hash and expects RDRAM as main memory.
   It never writes to the game, injects buttons, loads a state or changes
   playback speed.
3. At the title screen choose Options → Password and enter **ZVRKDM** for Water.
   Wait for control without moving. The reference display is
   `A47 F18 D0 S0 LINKED`. Counts can change with position and timing.
4. Tap Z, let go, and wait. In the reference run the display settles at
   `A1 F17 D47 S47 INVENTORY`. This is normal. Press Z again and release.
   Expect D and S to return to zero. Pause and quit normally for a control.
   At the title menu the observed steady count was A2 F63.
5. Repeat with **CNSZDG** for Earth. Expect about 24 active jobs near the
   start. Pressing buttons together with Z can park extra input handlers.
   The console lists the actual slots for each split.

A counts active jobs, F free records, D the slots missing from both lists,
and S the subset of D still behind a live saved list. A + F + D = 65.
The scheduler's own count includes detached jobs. S may drop while D
persists if a later inventory overwrites the saved roots. A nonzero
`next` with a zero `saved` is normal after rejoin. An incomplete sample or
three dots can occur while links change. Allow three consistent observations
for a status message. Mode is hexadecimal, queue IDs and counts are decimal.

## Searching for an abnormal split

Use frame advance for short experiments. Start near the Water spawn. Keep
the original button mapping and record any timing changes. The aim is to
place Z down and Start up on opposite sides of the game's queue drain.

1. Tap Start to pause. Release and wait for the pause screen.
2. Press and **hold Start** to resume. Try holding it alone for 10–15
   emulated frames. Add Z for 1–4 frames while still holding Start.
   Release only Start. Hold Z for another 16 frames.
3. Watch for **PLAY + GAP** (mode 02 with D above zero). Normal play with
   D0 or a normal inventory in mode 16 is a negative result. Close a normal
   inventory with a fresh Z press before trying another timing. Vary the
   interval before the first pause too. See the [denser input
   sequence](omega11-lifetime.md#optional-stock-timing-sweep) for Earth.
4. If PLAY + GAP persists, keep Z held, add Start to pause again, then
   release both. Look for **PAUSE + GAP** (1B). If the menu is responsive,
   try Z, Down, A, Up, A with separate presses and releases to select and
   confirm Quit. Follow the visible menu if your selection differs.
5. Wait at the title screen. Record whether D stays positive with the
   same slot numbers. Load Water again or **JYPPHD** for Fire. Record
   the new counts, whether mode 06 reaches 02, movement and pause response,
   and which platforms appear. **DETACHED** across menus and the next stage
   warrants inspection. A brief warning alone cannot establish a loss.
   Cold boot for a fresh baseline.

Copy the Lua Console output, core/version, stage, input sequence and frame
numbers. A short input movie starting from power-on is especially useful.
Keep ROMs, memory dumps and savestates private. Loading a state or observing
time go backwards starts a new sample history.

## Reading the log

With defaults the script buffers twelve recent samples and prints them
before a stable gap. Set `TRACE_FRAMES = true` in your local copy and reload
for a short frame-by-frame log. `raw`, `map` and `pad` show the input at
different steps. `q=[40,11]` means Z press and Start release were visible
in the same queue sample. **It cannot show which instruction ran first
within a frame.** A saved release handler can rejoin normally. The tick
and emulated frame counters are independent. See the [conditional
callback tests](omega11-lifetime.md#where-the-release-changes-the-result)
for the two reads that matter.

The roster shows slot, class, wait, saved PC and the raw +6E0 word. The
return column is only read for the recognized wait frame with an in-slot
stack pointer. Use the [roster key](omega11-lifetime.md#reading-the-roster)
and preserve stage identity when interpreting an overlay address. +6E0 can
be inherited or stale. It cannot establish ownership. Disable `LOG_ROSTER`
or `SHOW_HUD` to reduce output. Optional `TRACE_FIGHT` prints XP and raw
combat fields for selected live controllers with pool-shaped actor pointers.
X and Y are signed fixed-point words (divide by 256 for position).
This mode also makes no claim about actor liveness.

## Repeatable checks

`lua5.4 tests/bizhawk/controller_pool_test.lua` checks synthetic links,
stale roots, damaged lists, timing and reset handling without game data.
The optional [Ares64 host](../../../../tests/bizhawk/AresPool.cs) runs the actual
BizHawk core, its main memory and NLua, with adapters for frame stepping,
console and GUI calls. It does not test EmuHawk window layout or its
savestate events. For the Linux x64 2.11.1 release (archive SHA-256
`38c9c12287e337a0a6923fd527767c853457d61d71e7d8ad1a772d64ce8bc93f`),
set B to the directory containing EmuHawk.exe and ROM to the absolute
clean image path. Use Mono with its netstandard facade, a display and
the release's native dependencies. Run from the repository root.

```sh
script="$PWD/tools/bizhawk/controller_pool.lua"
mcs -out:"$B/Runner.exe" -lib:"$B/dll" -r:/usr/lib/mono/4.5/Facades/netstandard.dll \
    -r:BizHawk.Emulation.Cores.dll -r:BizHawk.Emulation.Common.dll \
    -r:BizHawk.Common.dll -r:BizHawk.Client.Common.dll -r:NLua.dll tests/bizhawk/AresPool.cs
(
  cd "$B" || exit 1
  export MONO_PATH="$B/dll:$B:$MONO_PATH" LD_LIBRARY_PATH="$B/dll:$B:$LD_LIBRARY_PATH"
  mono Runner.exe "$ROM" "$script"
  mono Runner.exe "$ROM" "$script" --sweep
)
```

The first run logged the 47-slot split at frame 2191 and rejoin at 2224.
The continuous sweep ran 10,372 frames in all. Its 96 input blocks included
84 resume entries and 12 inventory openings. A later block can close an
earlier inventory. We saw 12 combined queue samples and 72 each of the
single events, with zero sampled play or pause frames retaining the saved
head. These are observations of one route, not 96 independent trials.
Separately, replaying six conditional Water memory snapshots three times
each through the reader produced LINKED, INVENTORY, PLAY + GAP, PAUSE +
GAP and DETACHED at both title and restart. Those repeats test labels only.
