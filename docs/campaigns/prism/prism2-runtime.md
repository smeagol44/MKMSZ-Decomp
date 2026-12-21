# Prism II · Runtime cadence tests for the owner

Prism II measured timing rules by executing pieces of both games, and one
N64 emulator with no drawing cost. It has **no PS1 runtime evidence and no
console evidence**. These tests supply it. They only read memory. Test 1 and
Test 2 matter most and take about ten minutes each.

Keep ROMs, disc images, save states and movies private. The CSV logs hold
counters, player position and action numbers only, so they can be shared.

## What the logger records

[cadence.lua](../../../tools/bizhawk/cadence.lua) writes one line per emulated
frame: the retrace counter *extra*, game mode, state, stage, demo position,
draw flag, game clock, and the player's position, velocity, action and
animation stream offset. It checks that the stock dispatcher is loaded,
never writes memory and stops if time runs backwards.

On N64 it needs a core whose main memory is called RDRAM and is big-endian.
The project's reference is BizHawk 2.11.1 with Ares64. On PS1 use Nymashock
or Octoshock. The PS1 half was tested on synthetic memory only, so check the
first lines: *extra* must cycle 0, 1 or 1, 2 at the title screen.

## Test 1 · Attract demos, N64 and PS1

1. Cold boot. Do not touch the pad. Turn off rewind, run-ahead and cheats.
   On PS1 keep the disc speed setting at its default, and note the core.
2. At the title screen open **Tools → Lua Console** and run `cadence.lua`.
   If the demos start later than frame 6,000 of the log, raise `FRAMES`.
3. Let the Bridge and the Wind demo play to the end. Repeat once from a
   cold boot.
4. Send the CSV files with emulator, core and version.

```sh
python3 tools/cadence_trace.py LOG.csv                # periods per scene
python3 tools/cadence_trace.py --demo 1 A.csv B.csv   # Bridge, same tape
python3 tools/cadence_trace.py --demo 8 A.csv B.csv   # Wind
```

The demo tape holds one pad word per retrace and is the same data on both
games, so it is a free repeatable input.

The analyser infers a dispatch from each reset of the retrace counter in a
drawn loop. Treat an unusually long period as a stall or load until the
movie shows otherwise.

**What it decides.** The share of 2, 3 and 4 retraces per dispatch is the
console's slowdown. If the PS1 shows only whole steps where the N64 mixes 2
and 3, that confirms the pacing model in the report. If two runs of one
console differ, note where. The random word differs after a cold boot.

## Test 2 · One busy scene by hand

Use the same scene on both: Temple, first two enemies on screen, then stand
still for ten seconds, then fight for ten seconds. Record with the logger.
This gives slowdown in ordinary play, which the demos may miss.

## Test 3 · Bridge, the edited stretch

The PS1 has one more trigger near x = 13,333 and different scenery and
collision near x = 31,840 to 32,800. On each console walk both stretches
and note walls, ledges, hazards and doors that behave differently. A short
movie of each is ideal. Coordinates are in the log's `x` divided by 256.

## Test 4 · Wind, the extra enemy

The PS1 enemy list has one more spawn at x = −18,161, y = 744 (type 3).
Walk through that point on both consoles and count the enemies.

## Test 5 · Sub-Zero phase 7

Record ten minutes of varied fighting on N64: every crouch, crouch hit,
block and knockdown. The log's `stream` column is the animation offset. A
value from 1128 to 1151 (hex 468 to 47F) with Sub-Zero's bank loaded shows
that the N64-only phase is played. No such value is a useful negative.

## Test 6 · Console, if available

A capture card recording at 60 fields per second of the two demos on real
hardware. Count fields between position changes of the player for ten
seconds of each demo. This is the only test that measures true slowdown.

## The headless N64 logger

[cadence.c](../../../tools/runtime/cadence.c) runs the mupen64plus core with no
picture and writes the same CSV. **The owner allowed its use for the Prism II
cadence measurements only** (2026-12-21). Ask again before another campaign
uses it. Build and package names are in the file.

```sh
CADENCE_CONFIG=$(mktemp -d) ./cadence libmupen64plus.so.2 mupen64plus-rsp-hle.so \
    "$ROM" 9000 demo.csv --cpo 2
# Temple by script: Start twice, then hold right
... "$ROM" 6500 temple.csv --cpo 2 1400:10 1405:0 1460:10 1465:0 2300:1
```

`--cpo` is the cycles charged per instruction. It is a knob for asking what
slowdown does, not a model of the console. Runs are repeatable: the same
arguments gave the same log for 5,000 retraces.
