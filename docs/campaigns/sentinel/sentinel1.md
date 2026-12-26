# Sentinel I · Diagnostics and reliability

[Review #212](https://github.com/smeagol44/MKMSZ-Decomp/pull/212) ·
[Player instructions](../../../absolute-zero/RUN.md#report-a-problem) ·
[Private commands](../../../absolute-zero/README.md#failure-diagnostics-and-private-reproduction) ·
[Continuation](sentinel1-continuation.md)

Base `3ac6807` is merged v0.7.2 with [SOUL V](../soul/soul5.md) and
[Atlas V](../atlas/atlas5.md). The implementation through `aeea9d4` is for
independent review. No version bump, release, change to the cartridge build
or distribution of game data.

## What made the game return to the menu

Jax can send a still-armed opponent into a high launch whose animation is
missing from that opponent's current file. The guest hits an invalid address.
The application catches the execution error, closes the session and returns
to the frontend. This reproduces the reported symptoms without a native
process crash. The exact opponent and string in the player's original run
remain unknown.

In the Temple reproduction, the fourth hit of the first string put the
victim in reaction `80055364`. Its class 2 controller at `800F7C00` was
still live and referenced actor `8010C810`. The actor was kind 2, with
file `8021B910`. Action was `503`, combo count four. The launch motion
requests primary animation **30**. At `8021B988` the offset was
`FFFFFFFF`. [The selector](../../../src/n64/resident/mixed/actors.c)
adds the offset to the file pointer. Advancing that stream one byte before
the file produced an invalid frame. The recorded fault was
`step 386 PC 8001bda0 RA 80030e44: address 9021b911`, in
`actor_render_descriptor_bind` from `animation_advance`. The same absent
entry occurs on the armed kind 5 in Water. The Prison kind 21 guard has a
real entry. The evidence identified a missing animation transition while the
victim was still scheduled. We found no need to change allocation, process
lifetime, the renderer or the shell's failure policy.

The [high launch](../../../src/n64/resident/combat/heavy_reactions.c)
can run without first dropping the weapon. Imported combo data reaches
this combination of states. The [SOUL service](../../../absolute-zero/soul/act.c)
now observes that reaction at entry. **Only** kinds 2 or 5 with the explicit
absent entry call the recovered
[`monk_drop_weapon`](../../../src/n64/resident/combat/recovery.c)
at `800572C4` under the victim's own current controller. It swaps to the
complete file, updates kind, descriptor and traits and creates the detached
part. The service yields to the original reaction. This ordering is a
compatibility decision for imported fighters. Original sources, the stock
campaign without an import, healthy streams and all address traps are intact.
A malformed non-sentinel still stops the session.

## Reproduction

Use the native test targets, a clean MKMSZ USA Rev. 0 image and a private
Trilogy USA Rev. 2 import. Keep any user edits separate from this fresh
test roster. This is the first Jax string, from Temple checkpoint 2.

```sh
"$b/probe" "$ROM" --seed abc --options tale --stage 0 --retry 2 \
  --character "$cast/jax" --state 380,385,386,412,496 --debris 380,386,496 \
  --run 180:0,177:8000,4:0,2:10,3:0,2:10,3:0,2:80,3:0,2:80,3:0,2:2010,113:0
```

Step numbers count input **attempts from one**. Idle for 180 ticks, hold
left for 177, release for four. Hold each press two ticks, release three,
then allow 110 more ticks for recovery. HP, LP and HK mean high punch,
low punch and high kick. Away is right in this scene. Use `--options none`
for Randomizer. The probe's old `story` flag requests cutscenes in
Randomizer. The new `tale` route instead calls `randomizer_open` with
null rules and `randomizer_tell`, as the Story frontend does. The probe
uses the resulting extension for the requested retry. Randomizer normally
starts a stage at its entrance. The retry is a test setup.

| Input | Temple before the fix, both modes | With the fix |
|---|---|---|
| HP, HP, LP, LP, away + HP | Stop on 386 | Disarm, launch and land |
| HK, HK, away + HK | Normal reaction | Preserved |
| HK, HK, down + HP, HP, LP, LP, away + HP | Stop on 396 | Disarm, launch and land |

[disarm.py](../../../absolute-zero/tests/disarm.py) supplies only pad
inputs after entry for Jax in Temple. It uses one position adjustment
in Water and Prison and moves the Temple opponent once for Jade. It
checks hit counts, the combo action, the kind sequence, flight and landing
on the disarm paths, class `207` debris appearing and retiring, completed
steps and missing textures. A separate corruption control writes a bad
offset into **temporary guest RAM only**. It still fails at `9021B910`.

| Private cases | Before | Now |
|---|---|---|
| Three Jax strings × Story and Randomizer × Temple, Water and Prison | Eight stops, ten completions | 18 completed |
| Jade high launch × both modes × Temple and Water | Four stops | Four completed |
| Weapon state | Temple 2 and Water 5 still armed at the fault | 2 → 1 and 5 → 26, exactly one debris lifetime each. Guard 21 retained its bank |

## Fortress high launch follow-up

[Review #224](https://github.com/smeagol44/MKMSZ-Decomp/pull/224) covers a
different failure on the fourth hit. The [diagnostic writer](../../../absolute-zero/app/incident.c)
prints `kind` in decimal. The armed Fortress guard is **15** (`0x0F`).
Kind `0x15` is decimal 21 and has a working launch. The Windows report
at `5dd482b3b78a` and merged base `ad5bdf8` have the same gameplay code.

### A present slot can still be unusable

The [high launch](../../../src/n64/resident/combat/heavy_reactions.c) leaves
the guard armed. The [motion loop](../../../src/n64/resident/actors/reaction_motion.c)
selects primary animation 30 before it needs the first frame. In file
`0x23`, slots 30, 31, 33, 34 and 35 share offset `0x474`. Its first word
would select a descriptor at `+0x20002`, beyond the file's `0x1C7C0` bytes.
Checking for an absent slot or an in-range stream start misses this case.

In the local reproduction the word at `0x8026B4B0 + 0x20002` was zero.
[Descriptor binding](../../../src/n64/resident/render/descriptor.c) therefore
treated the file base as a frame and the word just before it (`80245EC0`)
as an alternate texture ID. The first dimension store landed at
`0x802E83F0 + 16 × 0x80245EC0 + 8 = 0x82746FF8` in 32-bit address
arithmetic. The interpreter stopped at `8001BF04`, the
lifted path at enclosing PC `80055364`, both with RA `80030E44`.
The victim controller was live. The stray words depend on the load layout.

The SOUL hook waits until the first `animation_advance` on that stream.
It requires the Fortress bank, current victim, armed kind, loaded file,
airborne action `503`, cursor, slot and first word. The recovered
[`grunt_drop_weapon`](../../../src/n64/resident/combat/recovery.c) changes
kind 15 to 14, switches to file `0x22`, updates traits and spawns the
detached weapon. It selects idle, so the hook reselects launch 30
(`+0x618` in this file) and lets the original frame advance run. The
landing and get-up now also use the complete file. Disarming at reaction
entry changed the last valid replay tick. Waiting preserves it. The
earlier monk fix, kick paths that already disarm, renderer and error
handling are unchanged. No fighter ID or replay revision exception is needed.

### Reproduce and check

This independently generated Randomizer fixture uses only controls after
entry. Its seed is a test input. Player seeds are absent from diagnostics.

```sh
"$b/probe" "$ROM" --stage 9 --difficulty 4 --lives 10 \
  --seed hotfix-1034 --options enemies,powers --character "$cast/jax" \
  --state 314,315,425 --debris 314,315,425 \
  --run 180:0,106:2000,4:0,2:10,3:0,2:10,3:0,2:80,3:0,2:80,3:0,2:8010,113:0
```

- Before the correction, the independent pad cases stopped on ticks
  315 and 325 for Jax strings one and three and 317 for Jade. The private
  input history separately reproduced the reported stop on tick 314 with
  all 314 pre-step checks matching. With the fix those checks still match.
  The guard kept 49 HP, dropped one weapon on 314 and recovered. Its debris
  retired on 364. Strict lifted and interpreter traces agreed through 464.
- [disarm.py](../../../absolute-zero/tests/disarm.py) now covers 30 scenes
  in both thread modes, including the unarmed Story guard, the ordinary
  kick, airborne heights and a changed first word which must still fault.
  A separate comparison of all four strings across seven Water rosters
  matched the baseline in 28 runs. Kinds 21, 22 and 23 stayed armed on
  high launches and dropped to kind 20 on the disarming kick.
- The Session test now feeds and checks the kick buttons too. In a private
  cold-start comparison, the fixed viewer played pre-fix clips ending on
  tick 313 and new 540-tick recordings through recovery at 60, 144 and
  240 Hz under simulations 1 and 2. No captures or inputs from the report
  are part of the repository. The media-backed reproduction ran on Linux.
  Windows CI exercises the application with asset-free fixtures.

## How to investigate a report

1. Open **Options → Export diagnostics** after restarting, or run the
   program with `--export-diagnostics`. Use the incident's own build
   identity and UTC start time. A recent clean session and an older failure
   can appear together.
2. Compare the mapped buttons, guest step, PC, return address, active
   controller and opponent records. For a controlled failure the sampled
   game summary can still describe the last completed step. Controller
   fields come directly from the stopped guest. A lifted call can report
   the enclosing function PC where the interpreter reports an instruction.
3. Run [reproduce.py](../../../absolute-zero/tests/reproduce.py) with the
   same private files. It expands button runs, invokes the regular probe
   without a shell, checks the input and rolling pre-step digest at each
   retained tick and reports the first divergence. A repeated guest stop
   remains a failing process. Never take a matching prefix as evidence that
   the last attempt completed.
4. For the original fault we linked the new recorder and probe against
   `3ac6807`'s SOUL action implementation and disabled the private test's
   deliberate corruption. The logged 386 inputs and 386 pre-step digests
   reproduced the exact same error at `9021B911`. The corrected path
   changes the victim before that access. With the deliberately corrupt
   control, replay on clean data correctly reports divergence at 386.

## Data, storage and failure boundaries

[Byward](../../../byward/include/byward/diagnostics.h) owns the local
writer, file rotation, export and native crash handling. Absolute Zero owns
the [observation of game state](../../../absolute-zero/app/incident.c).
An exclusive OS lock prevents another copy rotating a live writer's files.
The application can still play without writable storage.

| File in the user's `diagnostics` directory | Contents and limit |
|---|---|
| `session.log`, `previous.log`, `older.log` | Three 32 KiB segments. Build, platform, SDL, graphics backend, settings relevant to presentation, audio, loads, stage changes, periodic progress and errors |
| `failure.txt` | Latest controlled stop, atomically replaced before teardown |
| `fault.pending` → `crash.txt` | Preopened fatal record promoted at next start. Clean launches keep the last crash. Each incident fits in 48 KiB |
| `diagnostics.txt` | Explicit export, up to 192 KiB. Current report, last failure and crash, previous log. Under 400 KiB total steady storage |

Only mapped gameplay buttons enter the history, after input mapping and
story-page translation, before each attempted 30 Hz step. There are 600
detailed rows and room for 896 earlier button runs. The exact suffix remains
on prefix overflow and the file marks truncation. There is no per-frame disk
stream. Stage, retry, difficulty, roster identity, player, opponents,
inventory, equipment, controller and animation state, random state and
guest execution facts are recorded with bounded reads. IDs come from the
built-in roster or generic labels. No custom names, raw SDL/network logs,
account or seed text, player files, keys typed in menus, memory images or
proprietary media are copied. There is no automatic upload. Review reports
locally before sharing.

[Native handlers](../../../byward/platform/faults.c) freeze a previously
published complete page. Linux and Deck handle fatal signals using
preopened output and restore default termination. Windows uses the unhandled
exception filter and continues exception processing. The minimal dump
contains the signal or exception, code or flags and a main-image instruction
offset when available. An external module or an explicit abort can have an
unknown offset. No full minidump, stack, registers, process addresses or
heap are exported. Forced kills, early loader failures, stack exhaustion,
disk errors and OS fast-fail paths can escape capture. OS-managed dumps
are independent. Deterministic verification and reference replay runs leave
user diagnostics untouched.

## Verification and limits

- Both host-stack policies passed all 22 cases. All 28 imports passed the
  105-string roster sweep, special-move start checks and rival scenarios.
  All 84 random sequences across Temple, Water and Prison completed.
  Stock and 28 imports passed quiet movement with punch and landing controls.
- The Linux tests exercised real child termination, including SIGABRT and
  an illegal instruction in the executable, file rotation, writer exclusion,
  persistence, explicit export and privacy. [sentinel.py](../../../absolute-zero/tests/sentinel.py)
  also stopped a real Vulkan session. After two restarts the bundle retained
  both incident types. The healthy 840-tick Jax run matched the last 600
  digests after replaying the compressed prefix. Prefix exhaustion was
  rejected. A 4:3 Options screen was checked visually.
- All 36 local CTests passed. Private fresh launches with both source
  paths removed ran Story, Cyrax, Randomizer and an offline Archipelago
  seat for 840 ticks each, preserving settings and modified files. Checks
  excluded the test server, seed, paths and source names from the export.
- Headless and SDL offscreen Vulkan runs retained solo `f33831c0`, duel
  `6d82f43a`, Temple `b1087c80` and campaign `7dc16d36`. The accelerated
  campaign tour presented 37,376 ticks with no missing textures, mismatches
  or unproven calls. The isolated save check preserved bytes and timestamp.
  Live Temple reached exit 4,381 at 60, 120, 144 and 240 Hz with digest
  `2c02fb00`. These are software-rendered or simulated cadences.
- The Temple trace and five retries, campaign and shared-RNG traces,
  stage paths, text and sound checks passed. Strict comparisons had zero
  mismatches across 261,259 Temple calls, 5,576,706 campaign calls and
  1,937,576 assembly cases. Four locksteps had zero differing steps.
  Player comparison covered 931 snapshots × 20 fields, contact comparison
  8,214 results, stress four 20,000-tick sequences.
- No change to matched C, console build inputs, stock execution measurement
  inputs or the denominator. Retain 2,374 matches and 784,972 of 811,908
  bytes. Tracker updates add behavior evidence only. No new console rebuild
  or native execution percentage is claimed.

See [the PR](https://github.com/smeagol44/MKMSZ-Decomp/pull/212) for final
CI, package checks and any platform limitations. A CI window and a Linux
container cannot establish physical Deck controls, Windows hardware driver
behavior or audible speaker output. Recheck on device with a fresh roster
and one locally edited fighter.

The digest covers selected gameplay scalars. It does not serialize all
simulation state. A mid-run save, custom package, changed rule, external
Archipelago event or missing input prefix can require additional private
context. The reproduction tool refuses incomplete starts and network
sessions. It limits compressed prefixes to 36,000 steps. Future work should
define versioned initial-state and external-event contracts and compare
determinism across builds before using these observations for rollback.
No player replay or multiplayer feature is included.
