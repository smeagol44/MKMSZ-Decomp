# Gemini II · Arena fidelity

[PR #221](https://github.com/smeagol44/MKMSZ-Decomp/pull/221) continues
[Gemini II](gemini2.md) from `53b87ce` (#220).
[Player test route](../../../absolute-zero/RUN.md#local-versus) ·
[Local play](../../architecture.md#local-play) · [Verification](../../engineering/verification.md).

## How to read the comparison

The reference is the USA Rev. 0 game. I compared the matching controllers
with private, installed campaign runs, including targeted placements in
Temple, Prison and Wind. I checked object and floor records, successive
poses, actor states, sound requests and rendered frames. These comparisons
use the native renderer and campaign execution. They do not measure output
from a physical N64. Original media, extracted data, clips, traces and
screenshots stay local.

[Construction](../../../absolute-zero/game/queue.c) starts an isolated
campaign stage using the installed game. It copies model faces, vertex
colors, UVs, material modes and the required atlas into match memory, then
closes the source. The renderer projects the translated objects with the
live camera and sorts the surfaces by depth. The distant layers in Wind
and Prison are sampled backgrounds. Temple retains its room and extends
the tiled floor. Turning hazards off omits the moving geometry and blocks.

The matching files remain unchanged. [Environment](../../../absolute-zero/game/environment.c)
adapts controller timing and tests both actor boxes before either reaction.
[Arena](../../../absolute-zero/game/arena.c) decides health, scoring and
when to start another bout. [Fighters](../../../absolute-zero/soul/fighters.c)
calls the original box queries, contact, reaction, effects, animation and
sound services in the private match machine. No campaign save or continue
screen participates.

## Recovery and differences

### The Monastery

[Temple column](../../../src/n64/overlays/temple/temple_crushing_column.c)
at `802EFCC4` drives objects 311–314. The arena uses 313 and 314 with
wall boxes 24 and 25, translated to x = −468 and +468. Each 11-face
pillar has a 192-unit visible base. The wall is 280 × 451. The controller
uses a 100-unit half-width for the lethal center test.

Either grounded fighter can trip the column with the near edge of their
body box. The original wait of 10 fields takes five 30 Hz ticks. In the
campaign and the arena the bottom moved from −324 through −308, −276,
−228, −164, −84 and 0. In a standing test the body was caught at −164,
before the pillar reached the floor. Event 46 accompanied the crush and
487 the floor strike. The five dust effects use the Temple routine at
`802F0918` with a temporarily relocated record. Retraction uses slot
`0x15` and rises eight units per tick once clear. Frequency changes
the wait at the bottom. Both ends can fire independently.

### The Foundry

The reference is [Prison's crusher](../../../src/n64/overlays/prison/prison_crusher.c)
at `802EEF04`. Its [scheduler](../../../src/n64/overlays/prison/prison_mechanisms.c)
normally chooses among seven sites. Three sites at x = −512, 0 and +512
use the original heads 52/55/58, mounts 53/56/59 and floor and support
objects 31–39 and 191–193. The arena translates the floor at y = 192
to zero. Object 52 supplies the rest pose and 50 motion records for all
three rotations, including the moving pivot.

Frame 15 limits an airborne head in the path. Frame 16 activates the
block, contact and slot `0x114` (event 92). The center interval is ±76
with the source height test translated to y ≥ −191. The block lifts by
89 and then another 209 units at frames 27 and 29 and clears at 33.
Private Prison captures showed the same upright face on the grate at
frame 16. A regression caught interpolation showing frame 15 under a
zero-health HUD. The first contact now displays the current pose even
at interpolation zero. Only the idle spacing and starting offsets use a
repeatable arena schedule.

### The Floating Gardens

[Omega's platform analysis](../omega/01/omega-wind-platform.md) and the
[Wind controller](../../../src/n64/overlays/wind/wind_platform.c) at
`802EFEC8` identify the group table at `802F5F24`. Construction checks
the two endpoints, grab flag `0x800` and width against the installed rows.
Each of these groups has 190 faces. The cap, tapered stone and shaft
share a translation. The surface follows the installed width.

| Source floor | Scene objects | Arena x interval | Surface y |
|---|---|---|---|
| 42 | 698–701 | −737 to −314 | 0 |
| 43 | 703–706 | −221 to 210 | −82 |
| 45 | 713–716 | 309 to 737 | 0 |

The Wind retry 7 comparison showed the same cap, taper and neighboring
higher platform at the first site. New gaps and elevations allow jumps in
both directions. First landing requests slots `0x69` and `0x6A` and gives
the assembly a 30-tick tremor. The small horizontal and depth jitter is
visual. The contact plane stays stable. The campaign's eventual collapse,
weather scripts and one-way progression are omitted to keep the room playable.

The [resident floor solver](../../../src/n64/resident/combat/floor_contact.c)
normally compares against one player. The match adapter at `8002696C`
admits the second human when that actor is the contact candidate. Each
fighter owns their held floor and facing. The resident path catches on
descent, hangs in action `0x30F` and climbs via `0x308`. Down releases.
A throw ending on the catch tick must preserve the attachment and remove
residual horizontal velocity. Both actors can hold the same deck.
Sub-Zero, Scorpion and SOUL use available player or character poses.
[Other native bodies](../../../absolute-zero/soul/native.c) reuse their
own jump frames in a two-phase hold loop. They lack dedicated ledge art.

### Falls and finishes

The [stock fall sequence](../../../src/n64/resident/world/player_fall.c)
locks one player and expects a bottom surface. Ordinary jumps, attacks,
throws and launches retain their trajectories and can recover above the
commit plane. A free fighter at y ≥ 304 enters action `0x50A` with gravity
`0x7851`, a falling pose and a single slot `0xAA` request. The stock Wind
fall requested event 71 on tag 2. The match uses tags 2 and 3 so either
fall can end independently. The character voice map has no verified
dedicated long-fall cue for every body. All use the original scream.
Player bodies can advance to bank 1 stream 8. Others retain a knockdown
or fall pose.

The camera follows both actors, includes their vertical span and follows
the lower fighter through y = 480 before letting a committed fall leave
the picture. At y ≥ 1100 a ring-out costs a life or 40 HP is deducted.
These two thresholds replace the campaign speed trigger and floor impact.
There is no invisible ground splat. A surviving return stops the tagged
sound, clears motion, ignores held buttons until released and gives
30 ticks of protection. A horizontal boundary alone never scores a KO.

A direct authentic crush removes all remaining health. Edge contact and
Damage only use the ordinary difficulty's 16 HP, or 8 with armor. Each
body is latched separately during a stroke. Impact starts the original
burst and debris jobs when the actor and controller pools have room.
The Temple finish uses the common crushed stream at player file offset
`0xFC4`. A lethal crush leaves 24 ticks for effects and descent. Shake,
idle delays and the short result transition replace the campaign's long
wait, single camera job, pad pulses and continue panel.

One tick decides both outcomes. A sole survivor receives the round or
timed point. Both stocks are charged on a double loss. Equal rounds
repeat and a tied final stock or timed score draws. Respawns restart
the mechanisms away from their impact poses. Stocks and Timed add 15
protected ticks after the restart countdown. Restoring defaults enables
Authentic. Hazards Off removes both contact and scenery for the devices.
The Gardens exposes only its independent Falling rule.

## Playback and checks

New Versus clips use simulation 10. Revisions 6 and 8 retain the old
rule length, terrain, scheduling and digest. Current Training remains
on 9. A legacy profile without the additional impact preference reads
Authentic. Recording stores logical inputs and identities, never models.

- [Public checks](../../../absolute-zero/tests/arena.c) cover both bodies
  at each of five sites, simultaneous deaths, policy changes, cooldowns,
  scoring and fall boundaries. The frontend, shell and device tests passed.
- [Installed checks](../../../absolute-zero/tests/installed.c) add 16
  controller scenarios including interrupted throws, freeze, a thrown
  landing, launch recovery, voluntary releases and simultaneous returns.
  Two falls requested event 71 once each and returned at 126/166 HP
  under the 40 HP rule. A private check passed each real request through
  a fresh offline mixer. Events 6, 46, 60, 61, 92, 487 and both tags of
  71 each produced a nonzero peak with no dropped request. Both screams
  peaked at 13,182. All 46 mirror pairs (18 native, 28 imports)
  reached the upper deck with both slots by jump and by catch and climb.
  A packaged Linux menu tour confirmed the default and placement of
  Hazard impact directly below Hazards.
- Visual checks used offscreen Vulkan with a software GPU. Inspected
  4:3, 16:9 and 8:3 views, double catches, the collision frame, dust,
  debris, separation and a double descent. These samples showed no
  missing queue resources. Listening, physical pads, Windows graphics,
  Steam Input and Deck hardware remain owner checks.
- Twelve additional private timed matches combined Sub-Zero / Jax,
  Mileena / Scorpion, Cyrax / Sheeva and Shinnok / Classic Sub-Zero
  across the three arenas. The runs covered 14,304 simulation ticks.
  Replay reconstruction at 30, 60, 120 and 144 Hz respectively sampled
  15,930 viewer frames, including repeated respawns and split elevations.
  These are deterministic viewer schedules, not hardware throughput.
  Custom packages and the full matchup cross-product remain untested.

The owner packages use [the native workflow](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/52013703054)
for code head `d71f6e9` on test merge `cb6b957`. Linux installation,
migration, deleted-source restart and the installed campaign replay passed.
The replay ran 37,376 ticks with digest `7dc16d36`, no missing textures,
no mismatches and no dropped audio requests. The Linux and Steam Deck
AppImages ran on Linux. Each matched the 450 saved checks in three
current arena clips, three mixed-roster clips, three earlier Versus
clips and two earlier Training clips.

See the [PR verification record](https://github.com/smeagol44/MKMSZ-Decomp/pull/221)
for package identities, cold replay checks and CI.

## Gemini III handoff

Reuse the body snapshots, contact masks, effect timing and per-actor
held-floor handling. Bind them to live Temple triggers and original
schedules. Preserve the campaign's real floor and wall ownership.
Do not copy the match floor replacement, camera bounds, irreversible
fall planes or score and respawn policy into a campaign. Resolve both
human contacts before installing reactions. Keep actual teammates
separate from the current combat target and test a third hostile actor.
The second-human floor gate still has a room check. The dust launcher
borrows a controller argument area and restores it. Audit that borrowing
against live Temple controller ownership and pool pressure before reuse.
Campaign continues, locks, checkpoint revival and shared progress still
need an explicit co-op policy. This change adds no cooperative mode.
