# Gemini I · Combat stabilization and native movesets

[Owner drills and controls](../../../absolute-zero/RUN.md#training) ·
[Original assessment and combo timings](gemini1.md#verified-close-inputs) ·
[Reproduction](../../../absolute-zero/README.md#training-and-fighter-ownership) ·
[PR 219](https://github.com/smeagol44/MKMSZ-Decomp/pull/219)

Based on merged #218 (`3d7ee86`). This changes the PC Training application.
The N64 matching implementation, original files and Byward Engine are unchanged.
There are still 18 native player choices and 19 opponents. Guest players
remain exclusive to Training.

## Punch recovery

The [player dispatcher](../../../src/n64/resident/combat/player_dispatch.c)
treats primary slots 0E and 0F as a pair of seven phases. The two openers
lead to a repeat, two possible retractions and two ways to change hands.
An end marker delimits a phase. It does not guarantee the next phase belongs
to that move. Enemy attack code often needs only the first one.

- Shinnok's two entries share offset 035C. After three pictures and a
  terminator, continued advance reaches unrelated data. On #218 a simple
  one-tick HP press every three ticks after 65 idle ticks faults at tick 114.
- Sareena's entries share 04AC with the close sequence in slot 10. The
  same input leaves action 101 running through a roll. The actor can be
  on the floor throughout the apparent suspension. Releasing and pressing
  jump did not restore control.
- The initial 378-case ordinary-input screen found 22 failures across
  those two fighters, Earth, Wind, Fast and Water Monks and Prison Guard.
  Structural inspection also found incomplete punch pairs for Guard, Kia
  and Jataaka.

[Native preparation](../../../absolute-zero/soul/native.c) checks offsets
and phase endings, copies the relevant openers including Fast Monk's
timing commands, and builds the missing continuation phases from each
body's pictures. Separate entries bound short kicks, close and airborne
attacks, including the rotating air attacks. Original combo and NPC
consumers retain their scripts. The repeated attacks still run through
the dispatcher. No timeout or recovery reset is involved.

## Native inventory

The [Sigma II tables](../sigma/sigma2-catalog.md#kind-indexed-tables-hexadecimal-values)
and eight resident decision arrays from `800A32B4` through `800A405C`
identify candidate enemy actions. We followed branches into the resident
combat routines, including secondary paths outside the lists and Shinnok's
own decision code at `80048D90`. The earlier PS1 observations informed
the close combo checks. Only the N64 files and observed N64 behavior
determine admission here.

The table follows the standing command order in **Pause → Move list**.
Hold **Run** and tap HP, LP, HK, LK, forward + HP or forward + LP, in
that order. The attacks come from the game. These names and bindings
are PC additions. The [move table](../../../absolute-zero/soul/native.c)
maps them to resident entry offsets. Values are observed HP lost by a
stationary Normal Monk at 65 units, except Alignment at 255. They are
single test outcomes, so range, blocks and multiple contacts matter.

| Body (hex kind) | Moves in command order | HP lost | Other behavior and limits |
|---|---|---|---|
| Quan Chi (1B) | Flying shot, Burst, Thrown shot, Alignment, Vanish, Pulse | 28, 18, 20, 0, 0, 0 | Two close strings. Alignment lifts at range. Vanish changes sides. Pulse draws in a nearby victim. |
| Shinnok (1D) | Descending shot, Trailing shot, Volley | 36, 28, 36 | Ordinary damage immunity retained. Walk substitutes for run. The hostile proximity job and encounter progression stay out. |
| Sareena (1C) | Projectile, Dash, Kick pair, Retreating strike, Punch pair, Strike | 18, 32, 32, 22, 32, 18 | Two close strings and ground throw. |
| Kia (0D) | Looping blade, Returning attack | 18, 18 | Includes the related return path. Ground throw. |
| Jataaka (13) | Strike, Thrown shot, Leap, Double strike | 11, 20, 20, 32 | Ground throw. The prior three-punch test did not confirm her combo root. |
| Undead Scorpion (11) | Spear, Teleport dive | 8, 15 | Close kick string and ground throw. Block prevents the spear pull. |
| Strong Monk (09) | Power grab, Leaping slam | 29, 32 | Two close strings. Grab and slam use separate paired routines. |
| Guard (0E) | High shot, Low shot | 18, 18 | Ground throw. |
| Water God (0B) | Ground wave, High wave, Ground strike, Rising strikes | 22, 22, 30, 32 | The other vanish enters encounter-specific repositioning. |
| Fire God (0C) | Short flame, Advance, Uppercut, Relocate | 32, 30, 40, 0 | Relocate swaps sides. Ground throw. The separate enemy grab assumes an acquired victim and paired poses. |

Quan Chi's decision entries `CEF4`, `C994`, `CEA4`, `CDC0`, `CECC`,
`CCFC` (relative to `80000000`) reach the six routines in that order.
The player chooses the attack. Distance and contact still matter.
The AI's optional follow-up choices are separate from the move. Attack
policy cycles the available commands between ordinary decisions. It is
a practice opponent, with no encounter script.

- Sub-Zero (04) keeps his powers, original inputs and throw. Scorpion
  (12) shares the base player file, has a ground throw and lacks the
  spear decision and paired resource of 11. No borrowed spear.
- Monk (01), Earth (00), Wind (03), Water (1A) and Fast Monk (0A) and
  Prison Guard (14) retain ordinary melee and movement. Floor-aware
  jumps are approach decisions. No additional independent special was
  established. Staff Monk (02) disarms into Monk and stays opponent-only.
- Fujin (08) has takeoff and wind push decisions at `8000C408` and
  `8000C450`. The Wind overlay dependencies and missing ordinary slots
  (0D–10, 1F and 22–25) preclude a complete body here. Weapon variants
  05, 0F and 15–18 also lack an independent complete player bank.
- Where a safe ground throw is absent, close LP remains an attack.
  This includes the enemy-specific pairings of Strong Monk and Quan Chi.
  The seven verified native close inputs remain available without Run.
  There are 35 standing commands on ten bodies, up from seven.

## Paired combat and the room

[Training hooks](../../../absolute-zero/soul/fighters.c) redirect specific
verified reads of the campaign player in the caster, projectile and paired
victim paths. The player globals remain intact. Hero projectiles use the
player collision class. Enemy shots keep their own class. A spear victim
follows the moving child until release. The dive wraps around its target,
including near a room edge. Pulse briefly allows the pair to close past
their push boxes. Its late contact path runs through the interpreter.

The slam uses the thrower's surface when the target still has an airborne
floor sentinel. A hit can also reverse velocity between position integration
and floor contact. In a Sareena mirror this skipped the crossing at tick
4829 and led to the next floor at y=1923. Launching from the crossed
surface keeps the reaction velocity and lets normal landing finish.
This correction assumes the flat Temple practice floor.

For Burst and rising hits, bodies without the two player poses use their
airborne knockdown. A struck Staff Monk transitions to his unarmed file.
Shinnok uses his push response where the subtype would index beyond his
two callbacks. Ice shatter initiates respawn even at infinite health when
the effect removes the victim. Water God's surviving case is distinct.

Simultaneous casts could exhaust the texture stack and leave the parent
without its effect. The room backs unused fixed slots on demand and
retains the normal acquisition and release paths. Quan Chi's flying
effect reserves 128×128 for an observed 88×90 upload into the old 80×80
request.

The bounds are now −7987 to −6000, up from 977 to 1,987 units. The
original doorway is farther right at −5739. Spawn stays at −7775 and
−7615. The camera widens from scale 512 to 640 and follows the player
once separation exceeds 580. A distant static target can go offscreen.
Follow or Quick Reset brings the pair back together. The encounter,
pickup and exit restrictions from #218 remain active.

New Training and Reset Training use 1×. The three rates are 15, 30
and 60 simulation ticks per second. Quick Reset retains the selections.
[Format 1](../../../absolute-zero/app/clip.c) uses simulation 4 only
for new Training. Simulation 3 reproduces the old half-speed start,
bounds, command set and stream behavior, including legacy limitations.
Independent campaign rivals stay on 3. Versions 1 and 2 remain readable.

## Verification and scope

The following results are for USA Rev. 0 and the controlled installations
described in [the test guide](../../../absolute-zero/README.md#training-and-fighter-ownership).
No original binaries, recordings, diagnostic data or extracted files
are part of the change.

- The private regression used 64 neutral ticks in front of the available
  600 inputs. This assumption reproduced the original failing tick,
  PC, return address, cursor and invalid read on #218. On the new build
  both fighters recovered, jumped, landed and struck again through tick
  1160. The committed regression uses synthetic inputs.
- [Native combat](../../../absolute-zero/tests/native_combat.py) passed
  1,941 cases including 1,295 command and target combinations, measured
  damage and sound cues, release and follow-up inputs, repeated and blocked
  casts, mirrors, 108 seeded mixed bouts and both boundaries. The new
  interrupted-landing regression failed on the preceding checkpoint and
  passed after the correction. An additional 47 long Attack-policy bouts
  sampled both fighters over more than 6,000 ticks each.
- [Gemini sweep](../../../absolute-zero/tests/gemini.py) passed the 18
  sustained movement checks and 131 cases of 1,451 ticks each with all
  28 original imports available. It includes close strings, interrupts,
  concurrent Jax shots, sound ownership, rewind and the Temple rival.
  A separate check triggered each of the 35 moves against imported Jax on
  both sides. All 70 recovered and the native attacker jumped again.
- [Installed checks](../../../absolute-zero/tests/installed.c) exercised
  menu inputs, all three rates, resets, throw interruption, KO recovery,
  16 replacements, cold replay, altered prefix and dependency rejection.
  The installation run preserved player files and checked 7,185 character
  files. The unchanged stock path completed 37,376 ticks, digest
  `7dc16d36`, with zero missing textures, mismatches or unproven calls.
  The later contact correction affects only simulation 4. The Training,
  replay, roster and combat checks were repeated after it.
- [Native CI](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51965389735)
  passed 37 tests each on Linux GCC, Linux Clang and Windows ClangCL.
  The Byward, packaged Linux and Steam Runtime jobs passed. So did the
  tracker, Archipelago and verification without game files. The PR test
  merge `081183b` and runtime checkpoint `c19b323` share tree `cba1ef9`.
  The remaining changes are documentation only.
- Both packaged AppImages and the packaged Windows executable each
  matched all 450 visible checks for five local clips. Simulations 1 and
  2 ran 840 ticks each. Earlier Training and the new imported mirror
  ran 730 each. The new native combat clip ran 900, covering both punch
  regressions and Quan Chi's Burst, thrown shot and crossover.

For a private exchange, preserve known-good older clips before changing
builds. In the disposable installation run `installed_test training` and
`installed_test combat` to make the two new clips. Start each packaged
application with `--verify-clip FILE PROFILE` against the same installed
dependencies. Keep these files local.

The private exchange used Linux and an offline Wine guest under QEMU
for the Windows executable. CI ran the Windows window and replay tests
on Windows and the Deck package in Steam Runtime. Physical displays,
controller feel and Steam Deck hardware remain owner checks. These
samples establish input recovery and selected effects, without claiming
exhaustive timing, animation or visual parity for every interaction.
The tracker has no matching, campaign coverage or new platform change.
