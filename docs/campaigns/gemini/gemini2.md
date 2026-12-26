# Gemini II · Local Training and Versus

[PR #220](https://github.com/smeagol44/MKMSZ-Decomp/pull/220) builds on
`fae0e02` (#219). [Owner controls and test route](../../../absolute-zero/RUN.md#two-player-practice)
· [Architecture](../../architecture.md#local-play) ·
[Earlier combat findings](stabilization.md) · [Verification policy](../../engineering/verification.md).

[Arena fidelity](arenas.md) continues this work in PR #221. The layouts,
hazard rules and replay revision below describe #220 and remain relevant
to playback of older matches.

Two players can practice in Training or play a match from Play → Versus.
Both use the same 30 Hz simulation, independently of presentation. Play
remains local. No change to the matching reference, campaign allegiance,
save format, Randomizer progression, Archipelago protocol or tracker metrics.

## Checkpoints and review map

| Remote commit | Review focus |
|---|---|
| `d8e056e` | Byward device ownership and timestamp queues |
| `3f072bc` | Player 2 in Training, simulation 5, first three owner packages |
| `f593094` | Rules, selection, match lifecycle, contact geometry, two masks and Versus simulation 6 |
| `c98882e` | Arena materials and scenery from the installation, world projection, hazards and HUD |
| `d84e4e2` | Both slots' commands, contact timing, camera, item practice, Training simulation 7, regression checks and packaged guide |
| `fcea8ef` | Matched the release command clock and resolved launch-tick trades. A private test at this point showed why the new behavior needs separate replay revisions. |

The final change on `gemini/local-versus` separates the new 8 and 9
recordings from the earlier 6 and 7 playback paths.
The PR description carries the build revision and final package results
so those receipts can refer to the exact binaries submitted for review.

## What runs where

**Input.** [Byward](../../../byward/platform/devices.c) keeps each SDL
instance and bindings with a local player. Enumeration gives initial
suggestions for this launch only. A pad cannot occupy both slots. Sharing
a keyboard requires explicit selection and disjoint keys. Settings persist
the second bindings and match preferences. On removal or focus loss, live
local play pauses and clears input. Reconnect and select the device to
resume. Each controller can receive its own impact feedback. The app owns
the menus, pause, quick reset, replay and reassignment policy.

**Simulation.** [Play](../../../absolute-zero/app/play.c) samples held,
pressed and released edges from two clocks at one tick boundary. Only
logical actions enter the simulation. Training offers Player 2 alongside
the five existing policies, with separate health, energy, hit feedback
and move lists. Both players may pause, reset practice and save highlights.
Character and human/policy changes rebuild the affected room. A rematch
starts a new recording. The local fight has no world save or server seat.

**Fighter ownership.** Both humans enter the recovered player process
at `0x80028F3C`. [Fighters](../../../absolute-zero/soul/fighters.c)
supplies P2's action map, input histories, transition dispatch and power
callbacks. The application routes a known consumer of a global to its
owner while that job is executing. Native commands and installed SOUL
moves use slot-specific packages, owners and energy. The victim can
execute its attacker's reaction. Movement remains manual after a crossover.

Four reproduced issues drove the final changes.

- P2 could inherit the opponent body's step and travel at a constant
  horizontal rate in the air. The two walk tables and the player reads in
  `actor_run_airborne_motion` now follow the active fighter. In a mirror
  jump both reached the same height and the positions reflected to within
  four world units at tick 78.
- In a same-tick mirror punch, the earlier controller replaced the other
  action before its contact test. The ordinary strike path now defers
  installing reactions until both jobs have run. Both contacts must be
  real. The reproduced trade cost each fighter 16 HP in the recovered and
  interpreter paths.
- P2 used the direction-history timestamp for a SOUL charge. At the
  tested start it could release Mileena's Sai Blast early. Both slots
  now use the same 60 Hz move clock. A 19-tick hold fails and a 20-tick
  hold succeeds for each player independently. A second issue appeared
  at close range. A projectile could hit on the launch tick before the
  other controller ran. The deferred reaction also covers owned projectile
  contacts during concurrent specials, excluding pending ropes. Both
  shots launched, spent 28 energy each and left 139 HP each after the
  initial punch and projectile. Both execution paths agreed. Throws,
  captures and counters still have their own ordering. The checks do
  not establish frame advantage for every special or matchup.
- A Mileena interruption of Rayden's Polar Blast left a light attachment
  reading the reused action stack for one frame. Release the attachments
  before forced installation. The same seeded case and the complete
  local sweep finished without missing draws.

**Competitive changes.** Use common starting HP, configurable outgoing
damage and energy, and allow defeat through the Versus damage path even
for encounter-protected bodies such as Shinnok. Solo Training and campaign
encounters retain their earlier rules. The recovered bodies keep distinct
reach, speed, traits and move restrictions. Some have no safe ground throw
or a limited air set. Staff Monk stays an automatic opponent. The roster
is built from human-capable native entries and compatible installed SOUL
packages. Mirrors use independent labels and colored markers. No edit to
a package or palette is needed. The verified roster was 18 native and 28
original imports. Other user-created packages depend on their compatibility.

## Arenas and match lifetime

[Rules and geometry](../../../absolute-zero/game/arena.c) are small tables
and tick-based transitions shared by all three arenas. Match choices include
rounds, stocks or timed KOs, health, energy, damage, time, speed, traps or
fall rules, item frequency, pool and starter kit. Only applicable rows appear.
The two character cursors and confirmations are independent. During Ready
and the break, there are no combat inputs. Held countdown inputs must be
released. A fresh stage clears transient effects, actions and projectiles
at each restart. In stock and timed play the surviving side retains health,
energy and belt contents. Score a double KO in a single transition. Tied
rounds repeat. A final score can draw. The results menu offers replay,
rematch, new fighters, rules and exit.

| Arena | Geometry relative to the center | Interaction |
|---|---|---|
| The Monastery | Temple floor, bounds ±550 and spawns ±128 | Pillars at ±418. Turn them off for an open floor. |
| The Floating Gardens | Outer decks at ±165…490. Center deck from −114 to 114, raised 62. Spawns ±247. | Two 51-unit gaps. Falling costs a stock or KO, or 40 HP with a return and brief protection. |
| The Foundry | Single deck, bounds ±522 and spawns ±294 | Three alternating hammers at −152, 0 and 152. |

The [Temple column](../../../src/n64/overlays/temple/temple_crushing_column.c)
and crusher reactions provided references for contact and knockback.
The arena clock, shapes, timing and targets are native adaptations. The
Foundry does not run a campaign hammer controller. Each trap warns for
30 ticks, drops, hits on phase 40 and retracts through phase 68. Both
actors can be hit on that tick. Damage is 24, or 12 with armor. The
reaction goes through `0x8002E078` and `0x8004E904` when safe. A paired
throw keeps its animation. The score still sees both health totals.

`fighter_arena` replaces the transient floor rows at the pointer in
`0x800C2568` after setup. Each row occupies 0xB8 bytes. The original
floor contact machinery handles jumping and landing. [Queue](../../../absolute-zero/game/queue.c)
takes static Wind or Fortress scenery and material samples in an isolated
stage and releases that source. New decks, warnings and pickups use the
same projected center and floor as the actors. The camera reuses opponent
tracking, centers between both players and pulls back for separation or
height. It caps extreme pullback for readability. All rooms use the
practice room audio environment. Distinctive campaign scripts, moving
backgrounds and separate arena soundtracks are outside this implementation.

A loose item has one owner at pickup. Sample both distances first, ignore
full belts and leave exact ties available. Inventory cycles a three-slot
belt. Use away from a drop activates herbs, energy, armor or fury. These
four effects belong to the match. Two-player Training places a chosen
drop at the midpoint. Solo practice keeps its original inventory and
eight floor slots. No progression items enter Versus.

## Replay boundary

[Format 1](../../../absolute-zero/app/clip.c) keeps the prefix needed to
reconstruct the last 450 ticks. Press the mapped replay action or save
from pause. The gallery identifies both local fighters and the arena.
Logical masks, installed character identities and digests, hues, edits
and initial settings travel with the clip. Score, timer, draw order,
spawn sequence, effects, and the stage's random state are rebuilt from
the same start. The digest includes the two-player and match state.
No physical IDs, profile, media or network connection are replay inputs.

| Simulation | Reader path |
|---|---|
| 1 and 2 | Existing campaign, Randomizer and Archipelago paths, retaining their original pool and character dependency handling |
| 3 and 4 | Historical Training rules, plus the established independent Temple opponent path for 3 |
| 5 | The first two-player build. Keep its movement, item and command behavior for old recordings. |
| 6 and 7 | Earlier Versus and Training clips from the gameplay checkpoint. Preserve their charge timing and projectile reaction order. |
| 8 | Versus. Require one initial reset with both fighters and matching rules. Record two logical masks. |
| 9 | Current Training, including policy changes, second energy, independent controls, belts and quick resets |

Replaying a two-Jax simulation 7 clip from `d84e4e2` with the new trade
policy first diverged at tick 91. Its dedicated reader now matches all
450 checks, as do the three saved simulation 6 matches. A separate live
Mileena mirror in the Monastery verifies simulation 8. At 19 ticks neither
fighter spends energy. At 20 both spend it, both projectiles land and
both end at 128 HP after the two punches and the trade. Keep the
unversioned intermediate experiment `fcea8ef` out of distribution.

Do not silently apply later changes to an earlier reader. A simulation
change that affects recorded outcomes needs a new revision or proof that
existing recordings still reproduce their checks.

## Evidence

[Private reproduction commands](../../../absolute-zero/README.md#two-local-players)
use a disposable installation. Do not upload its resources or clips.
The automated cases use synthetic inputs. They establish behavior under
the tested conditions. Hardware and human playtesting remain separate.

| Scope | Observation |
|---|---|
| Device and UI | Virtual SDL pads in reversed order, opposing sticks, trigger, button, rejected duplicate assignment, removal, reassignment, focus loss, shared keys and sub-tick presses passed. Frontend, shell, clock, local routing, arena rules and engine boundaries passed. |
| Slots | Reversed guards took 3 chip damage. Both close throws did 30 damage and failed out of range. P2 turned manually, performed an air attack, froze P1, launched with Polar Blast and used both slides. Reversed Jax inputs suppressed only that player's shot. Valid simultaneous missiles spent equal energy, played sound and damaged both. |
| Sustained combat | 230 seeded local cases including mirrors and exchanged slots ran 278,288 ticks without a reported missing draw or stopped stage. Largest final region total 1,458,432 bytes. This measures registered regions only. The sweep checks stability. Swapped outcomes can differ. |
| Regression | 1,941 native combat cases passed, plus the prior 131 cases of 1,451 steps each and 18 native contact checks. The original campaign run completed 37,376 ticks at digest `7dc16d36`, zero missing draws, mismatches or unproven calls, zero dropped or delayed audio. These unaffected checks preceded the final human-only fixes. |
| Installed application | Migration, cold restart after removing both source copies, four existing play modes including an offline Archipelago seat, solo Training, 16 replacements, interrupted throw, KO reset and replay passed. Player files were preserved and 7,185 character files checked. Final local checks repeated joining, changing behavior, P2 reset and replay, contested item use, all three arenas, results, rematch and reselection. |
| Geometry and rules | Both slots landed on the high deck for 46 mirror pairs. Falling, 40 HP return, knockouts, timer, simultaneous damage, stock and round transitions, exact pickup ties, survival, timeouts and draws were exercised. Visual inspection used offscreen Vulkan at 1280×720, including platform jumps, selection and the three arenas. |
| Extended check | A private installed harness ran 18 additional timed matches and replayed all 21,156 ticks through the viewer. Six per arena mixed Jax, Mileena and Shinnok, including mirrors, different HP and energy choices, items and both trap settings. The full cross-product remains untested. |
| Negative controls | Changing P2 input caused playback divergence. A changed fighter dependency and altered prefix were rejected. The reader tests also reject truncated, modified and future-version recordings. |
| Cold compatibility | Linux read existing simulations 1–4 and both intermediate simulation 5 samples, with 450 checks each. Current Training and three Versus highlights also matched. |

For presentation sampling, a private variant of the installed viewer test
opened the two-Jax clip and three arena clips at 30, 60, 144 and 240 Hz.
For frame index `n`, advance to `clip_first + 1 + floor(30*n / Hz)`
with interpolation fraction `(30*n % Hz) / Hz`, stopping at the end.
Every run matched 450 checks per clip. The earlier gameplay checkpoint
ended at `e920dbb9` for the two-Jax highlight. With the new contact
handling that ends at `06dd4a38`. The three arena tests retained
`ecf0afdc`, `de1d1a3b` and `a715d99f` respectively. The four clips
together took 4.92–5.01 seconds per rate after the change on the Linux
worker, with peak RSS 148,216 KiB across the processes. This measures reconstruction and
sampling including cold setup. It does not measure rendering FPS or input
latency on a player's machine.

## Packaged checks and remaining risks

The intermediate milestone delivered Linux and Steam Deck AppImages and
the Windows x64 application from revision `a88d22a27d03`. Both AppImages
on Linux and the Windows package under Wine in an offline VM replayed
the same 450-check simulation 5 clip. That build is kept for comparison.
Use the final packages for all current modes.

Before the last charge adjustment, [native CI](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51980311356)
and the other PR checks passed at `d84e4e2` (test merge `dcebc7d66817`).
Both packaged AppImages on Linux matched two intermediate and two current
Training clips and three Versus clips. The packaged Windows binary under
Wine matched the current local Training clip and all three arenas. The
[PR verification record](https://github.com/smeagol44/MKMSZ-Decomp/pull/220)
distinguishes those results from the final builds. Only distributable
application files, their guides, runtime source where applicable and
licensing material belong in the owner ZIPs. Retain installed game
resources and all replays privately.

For owner testing, follow the [owner test route](../../../absolute-zero/RUN.md#local-versus)
on the intended hardware. Check two identical pads, a shared keyboard,
keyboard plus pad, and Deck controls plus USB or Bluetooth. Disconnect
during a hold, reconnect, reassign, and check both controls and vibration.
Repeat a crossover, high jump and a launch in 4:3 and wide views. Save
a replay on the results screen and check it from Extras after a restart.
Test native Windows presentation and audio, Steam Input, focus switching,
physical latency and pacing. Hardware feel, custom character edge cases,
extreme camera framing, tournament balance and multi-hour memory behavior
remain open. Report the revision, devices, controls, matchup and rules.

## Handoff to Gemini III

Start from the two logical streams and bindings. Keep player slot, live
controller generation, team and current target separate. The current second
human still occupies the enemy role. Before adding progression, establish
a two-ally Temple room with a third, independently targeted hostile actor.
Audit class searches, victim selection, paired reactions, projectile
filters and sound ownership in that scenario. Recheck controller and actor
capacity with the full encounter running. The isolated fight proves no
headroom for a second player in a populated campaign stage.

Then resolve doors, camera volumes, elevators, ropes and transitions
against both actors. Decide when either player may advance, die, respawn
or claim a pickup. Establish ownership of shared keys, XP, inventory and
checkpoints before writing a campaign save. Add replay coverage for the
first shared transition. Cooperative progression, networking, enemy
randomization and public arena editing remain future work.
