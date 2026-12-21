# From controller samples to cold contact

Run `python3 tools/trace_contact_commands.py "$ROM" --compare` with the
research dependencies. Omitting `--compare` runs the stock image alone.
The [XI observations](omega11-collision.md) still apply to their fixtures.
This [probe](../tools/trace_contact_commands.py) replaces the manually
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
[Character selection](../src/character_select.c) can write index 10.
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
