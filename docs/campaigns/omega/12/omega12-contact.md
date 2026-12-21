# From controller samples to cold contact

Run `python3 tools/run_trace.py contact_commands "$ROM" --compare` with the
research dependencies. Omitting `--compare` runs the stock image alone.
The [XI observations](../11/omega11-collision.md) still apply to their fixtures.
This [probe](../../../../tools/traces/combat/trace_contact_commands.py) replaces the manually
installed actions and positions with pad samples, two retraces per pass,
stock placement, opponent decisions, stage contacts, actor separation and
the mode-2 camera update. It uses the ordinary N64 ROM.

The [Wiki move records](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Player-Actions-and-Special-Moves.md)
give the commands. The default remap at 800145D8 converts sample bits
40 and 80 hex to LP and HP respectively. 80015950 filters rising edges
against **two** prior samples. The frame loop takes pending IDs in reverse
order and clones the input handlers. The histories start empty. All
subsequent writes and lookups, trigger scans at 8004A0E0 and installs at
80032CD4 run on the CPU model. The named move entry is never injected.

| Fixture | Command | Dispatch pass and source class | Free controllers / actors before request | Peak controllers at end of a pass |
|---|---|---|---|---:|
| Fire selector 5, walk right 35 passes | Down, Forward, Forward + LP | 61, 0x700 | 56 / 77 | 17 |
| Same, walk 70 | same | 87, 1 | 54 / 74 | 17 |
| Fire selector 5 | Down, Forward, neutral, Forward, Forward + HP | gate rejected | — | 8 |
| Test Characters index 10, stage 7 | same HP, hold | 45, 46, 47, all class 1 | 57 / 68, 55 / 67, 53 / 66 | 24 |
| Same test with 3,350 XP | same | gate rejected | — | 7 |

Passes start at zero. All but the last fixture supply 20,000 XP.
Fire clamps to 3,350. On the longer walk, player X −93 and opponent X 61
are already close enough for preflight. The shorter walk needs the
projectile, with X −400 and 61 at contact. Each run starts one emitter
and eight particles. The HP success starts three emitters and fifteen
particles. The probe follows each requested slot through first dispatch
and exit, checks the opponent and its actor at emitter entry, and
requires all tracked children to exit within the window. The comparison
checks the logged events, slot addresses, meter samples, XP, request
snapshots and end-of-pass peak against the excluded collision trial.

## What the test stage establishes

The [Wiki stage comparison](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Flow-and-Selector.md)
describes the negative selector path. There is also a different route.
[Character selection](../../../../src/n64/resident/ui/character_select.c) can write index 10.
Stage 10 with a nonnegative selection and stage 7 share 80011070,
which sets stage ID 7. In 80065668, record 10 at 8009AC0C + 10 × 28
selects file 21 hex and kind 12 decimal. This branch publishes the
class 0x71 spawn and clears 800EEC1C while retaining the enabled
802C1A04. The stock command therefore works **given the fixture XP**
and the positive branch. No stock menu route with that XP is established.
The password that supplies 20,000 selects stage 9.

These are partial scenes. The probe supplies initialized player type,
stage globals, XP and input mode. It reuses XI's stock packages and
geometry, models sound, display, file services and pad sampling, and
omits parts of stage setup, HUD and overlay activity. It integrates the
two actors and any class 0x700 actor. It does not reproduce console
timing, every moving effect, a whole stage population or the original
menu flow. It establishes neither a controller reserve nor a playable
exhaustion scenario. The isolated XI stress case is still useful for
checking the first failed access.

## A separate contact test for Ice Clone

[The player move](omega12-combat-stores.md) publishes class 0x204.
[800598BC](../../../../src/n64/resident/actors/effect_processes.c) waits ten times, then checks for
contact after each of 42 waits. The [later oscillation](../../../../src/n64/resident/unclassified/8005/segment_wp_80059c80.c)
also checks after every wait. Both use 80059D6C, independently of
8002BADC. The tests query classes 2 through 5, skip action 0x502 and
zero +654, and compare inclusive fixed bounds. Holding left and top
initially fixed, the clone doubles height, extends right by one third of
the width, then extends left by one third of the **new** width.

Run `python3 tools/run_trace.py combat_stores "$ROM"`. Sixteen synthetic
fixtures run the stock checks and allocator. For width and height 9,
origin zero and no descriptor offsets, the effective X bounds are −4
through 12 and Y bounds 0 through 18 in 512-unit steps. Contacts
exactly on each edge return 0x8000, separation by one fixed unit
returns 0x4000. The kind-2 case publishes the target links on the
player and requests 800557E0. Kind 29 reports contact without that
request. Kind 12 instead requests 8003FDD0, with count 8, offset
−0xA00 and **the clone itself** as owner. The store at 80059F8C
is first even with no free controller. Audio, map selection and
reaction installation are modeled. No response child runs.
[80059BEC](../../../../src/n64/resident/mixed/combat_transitions.c) requests an additional effect
and waits six before releasing the actor. This leaves an opportunity
for the snapshot, without proving owner lifetime under interruption.

The [excluded trial](../../../../experiments/omega12/global_80059D6C.c) has the
correct 644-byte extent and two differing words at 80059EB8 and 80059EBC.
Run the following command to inspect the compiler differences.

```sh
python3 tools/workbench.py --rom "$ROM" check global 80059D6C 80059FF0 experiments/omega12/global_80059D6C.c --diff
```

Both versions now use v0 for the comparison and execute the three
increment slots unconditionally. Keeping both other bounds live through
the final test, then consuming the bottom coordinate separately, leaves
only a3 versus v1 for the bottom reload and its use. The seven-word
form let the comparisons overwrite live bounds. Pinning a3 in the C
also moves the MFHI temporaries from a3 to t0 in both earlier divisions.
No coverage or semantic credit is assigned to this trial.
