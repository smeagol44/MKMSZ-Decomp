# Operation Sigma II · Character Systems

Sigma II is a semantic campaign. It adds no matching bytes. It reviews
512 of the 513 exact functions from `8002B000` up to `80061000` that had no
ledger row. The remaining one, the strike wrapper 8002BA04, belongs to Omega
XIV. The reviewed functions are player moves, combat, specials, combos, reactions, throws, kind-specific
attacks and the shared pieces they use. It then describes how those parts
interact, and which of their interfaces an independent custom-character
framework can rely on.

Started from `63692ca` (merge of #163, Atlas I). Evidence tool:
[`tools/sigma2_characters.py`](../../../tools/sigma2_characters.py).
Generated tables: [character catalog](sigma2-catalog.md). Ledger: the five
`config/semantics/sigma2-*.tsv` files. Contracts:
[`config/contracts/sigma2.tsv`](../../../config/contracts/sigma2.tsv).

## Accounting

| Measure | Sigma | Sigma II | Change |
|---|---:|---:|---:|
| Exact functions | 2,253 | 2,253 | 0 |
| Matching C bytes | 721,472 / 811,908 (88.86%) | 721,472 / 811,908 (88.86%) | 0 |
| Descriptive names | 1,070 | 1,267 | +197 |
| Established | 1,124 (354,556 B) | 1,657 (473,584 B) | +533 (+119,028 B) |
| Partial | 276 (87,212 B) | 255 (84,656 B) | −21 (−2,556 B) |
| Unclassified | 853 (279,704 B) | 341 (163,232 B) | −512 (−116,472 B) |
| Types / fields / signatures | 93 / 440 / 234 | 94 / 450 / 260 | +1 / +10 / +26 |

Established rows now cover 65.6% of the matching C bytes, or 58.3% of all
mapped CPU bytes. Of the 512 new rows, 489 are established and 23 partial.
Another 44 existing rows moved from partial to established, 41 of them Sigma
rows whose callee is now identified. The renames change spelling only.

## How the findings are supported

| Label | Meaning |
|---|---|
| Decoded | Read from the stock ROM by the tool. Every code pointer must start a known function. |
| Executed | One function run in Unicorn on synthetic controllers. Callees outside the test are replaced by recorders. |
| Read | Follows from the matching C and its callers. |

**None of this observes a running fight.** The Randomizer Wiki has runtime
confirmation for some of the same mechanisms on its own patched builds. That
is cited as background, not as proof of a row here.

The tool decodes 200 code pointers, 498 strike slots over 28 kinds and 9
special records. It executes 79 distinct reaction routines, 9 ordinary moves
and 10 throws, and then 3,053 cases against the shared primitives.
Rows that name the tool as evidence are decoded or executed. Rows that name
this report are read.

## How the systems interact

```text
pad edge ── func_800155C0 ── history rings, request slot (+6DC)
                │                    └── 80028F3C player state machine ── ordinary move / jump / block
                └── per-kind press handler ── special record or chord ── install_action(special)

decision root 80003B54 ── kind lists (Sigma) ── the same moves, combos and throws, or a kind attack

move ── action_begin ── animation slot ── strike record ── 8002BA04 (8002BADC)
                                                │ contact
                 victim controller: reaction 800A1190[index] ── reaction_preamble ── hook ── motion
                                                │
                              landing / get-up / block return ── action_exit 800328FC
                                                │
                       player state machine, defeat sequence or decision root
```

1. **A character is an actor kind.** Actor `+78` indexes about twenty parallel
   tables. No single character record exists. The set is listed under
   [Kind-indexed data](#kind-indexed-data).
2. **A controller owns behavior and the actor owns presentation.** One
   controller runs one process at a time. `install_action` (80032CD4) replaces
   that process from outside, and the restart macros replace it from inside.
   Neither returns, and neither runs cleanup. Whatever the old
   process owned must be released by the new entry or by `action_exit`.
3. **Player and enemy share the move code.** `controller_is_player` (80055FBC)
   reads `+6BE` bit 0, which 80028F3C sets at entry. Moves, combos and throws
   are reused by enemies. Only the input wait differs.
4. **The attacker chooses the reaction.** A strike record names a reaction and a
   block index. The victim's kind only affects hooks, sounds and exceptions
   coded inside the reaction.
5. **All ordinary endings meet in `action_exit`** (800328FC). It returns to the
   player state machine, the defeat sequence or the enemy decision root.

## Recovered subsystems

Every function has its own row. This table gives the reasoning per family.
The [function index](sigma2-catalog.md#function-index) lists all 512 addresses.

| Family | Main addresses | Basis |
|---|---|---|
| Input and history | 8002B16C–8002B234, 8002B6B0–8002B72C, 80032C2C–80032C98, 800344F4 | Bit tests on the held halfwords and ring arithmetic. The side, back and toward tests are executed. |
| Player moves | 8002B2B0–8002B640, 8002E978, 80031FB4, 800320A4, 80032EBC–80033FC8 | Move table and request maps decoded. Action, slot, strike, period and polls of nine moves executed. |
| Action start and end | 80032880, 80049F90, 8004D1BC, 8003278C–80032810 | Field writes. Both begin routines executed. |
| Specials | 8003C7E0–8003CFAC, 80049BE8–8004A888, 8004AA4C–8004D05C, 80059670–8005A750 | Records decoded. Sequences, conditions and slide chords executed against tier, mana and state. |
| Combos | 8004D280–8004DB14 | Records decoded. Selection executed for every record, condition and extra-button case. |
| Reactions | 8004E0C0–800533C8, 80053410–80055FE0, 80057098–80059208 | Table decoded. Each routine executed to its first ending. |
| Throws | 8002E538–8002E944, 8005AA28–8005B9D0 | Table decoded. Damage and release values executed. |
| Kind attacks | 8003CFF4–80049AA8 | Callers in the Sigma decision lists fix the kind. Strike indices are arguments. |
| Placement and walls | 80034C8C, 80052788, 80052810, 80031CA8–80031F70, 80032734 | Executed with walls and opponents on both sides. |
| Hazard hits | 8004E6A8–8004FD64, 800510D8–800513AC | Overlay callers. The push or launch direction comes from `args[6]`. |
| Stage, save, audio and render helpers in the range | 80034B6C–80034C60, 80035578–80036824, 8003A694–8003C780, 80057884–80057AD0, 8005DA5C–8005F54C | Callers and field writes. Not character systems, but inside the reviewed range. |

### Player state and requests

Actor `+E8` points to an input map of twelve halfwords, one per event. A pad
edge goes through `func_800155C0`. It appends the event to the history,
reads the request slot from the map into `+6DC` and installs 80028F3C. It then
runs the press handler for the actor's kind.

| Map | HP, LP, Block, HK, LK | Turn |
|---|---|---|
| 8009F988 empty | none | none |
| 8009F9E8 standing | 9, 10, 11, 12, 13 | 23 |
| 8009F9D0 crouch | 4, 5, 6, 7, 8 | 24 |
| 8009F9A0 somersault | 2, 2, none, 3, 3 | none |
| 8009FA00 vertical jump | 14, 14, none, 15, 15 | none |
| 8009F9B8 attached | none | none |

`player_process` (80028F3C, matched in [Omega XII](../omega/12/omega12-dispatch.md))
consumes the request once and jumps through 25 slots. With the callees now
identified, every slot has a gameplay reading:

| Request | State or move |
|---|---|
| 0, 1 | Standing: idle, then walk, run, jump, crouch or block from the held input |
| 2, 3 | Somersault punch 80033E48, somersault kick 80033CC8 |
| 4 | Uppercut (HP while crouched) |
| 5, 7, 8 | Crouch punch, high kick and low kick, then back to the crouch or rise |
| 6, 20 | Enter and hold the crouched block |
| 9 | HP: close opens the punch combo 8004D3A8, otherwise the punch chain with action 0x101 |
| 10 | LP: throw 8002E944 when `throw_find_target` accepts within 0x50 pixels, otherwise the punch chain with action 0x102 |
| 11, 21 | Enter and hold the standing block |
| 12 | HK: back held gives the sweep, else close gives the kick combo 8004D280, else the high kick |
| 13 | LK: close gives the kick combo, else back held gives the roundhouse, else the low kick |
| 14, 15 | Vertical jump attacks (80033914 with 0 or 1) |
| 16 | Jump: a diagonal starts the directional jump 8002B394, otherwise the vertical jump |
| 17, 18, 19 | Enter, hold and leave the crouch |
| 22 | Pickup, or standing when no pickup is active |
| 23, 24 | Turn while standing or crouched |

* The order of tests differs between the kicks. With back held and an opponent close,
  HK sweeps and LK starts the kick combo.
* The punch chain alternates strike records 2 (HP) and 3 (LP), animation slots
  0xE and 0xF. Each hit allows five ticks for the next HP or LP press.
* The state machine clears the input map to 8009F988 before most moves. A move
  therefore cannot be interrupted by its own button until `action_exit`
  restarts the state machine and slot 0 or 1 restores the standing map.
* A kind that runs `player_process` must supply strike records 2 and 3 and the
  slots above. The routine indexes `800AF340[kind]` directly.

The press tables at 800A09C4 hold a handler **only for kind 4**. Every other
kind has a zero entry for each event, and the stock release tables hold empty
stubs. A player with another kind number has no specials until these entries
are filled.

### Action definitions

There is no action record. An action is the process entry plus the values it
passes on: an action ID in `+6AA`, an animation slot, a period, a strike index
and a recovery ID. `action_run_strike_window` (8002E978) takes most of these as
arguments, and is the closest stock equivalent of a move definition.
The [move table](sigma2-catalog.md#ordinary-moves-with-a-strike-window) lists the
values used by the nine moves at 8009FB08.

Two start routines exist. They are not interchangeable:

| Routine | Ordinary 80032880 | Special 80049F90 |
|---|---|---|
| Snap to floor | yes | no |
| Face the opponent | no | yes |
| Stop, protect (`+6BE` bit 4), empty input map | yes | yes |

### Animation sequencing

* A character file starts with a table of 65 primary offsets. The secondary table
  begins at `+0x104`, so primary index 65 + n reads secondary slot n.
* `animation_select_stream` (8002FE54) takes a table and a slot and performs no
  bounds check.
* Combo records use a packed halfword: the slot in the high byte, bit 7 for the
  secondary table, and a phase starting at 1 in the low byte.
* Engine code selects some primary slots for **every** kind:

| Slot | Use |
|---|---|
| 0, 1, 2, 3 | idle, walk forward and back, turn |
| 4, 6, 0xC | crouch, crouched block, standing block |
| 7, 0x1D | crouched and standing high hit |
| 0x16, 0x1A | vertical jump, landing |
| 0x1C, 0x1E, 0x1F, 0x20 | stagger, knockdown, sweep fall, stumble |
| 0x21, 0x22 | get-up |
| 0x32 | dissolve |

These labels come from the code that selects the slots. The artwork was not
reviewed.

### Special-move dispatch

A special record is 44 bytes: two button masks, a mode, a test, an entry,
an age limit and two token lists, newest first. 7 is down, 8 left and
9 right. `func_80049E60` picks the list by facing.

1. The press event supplies the button. The mask only lists the buttons that
   **may** be held. `input_test_extra_buttons` refuses others.
2. The oldest listed token must be no older than the limit in ticks.
3. The test returns 0x4000 to refuse. A refusal **ends the input process**, so
   later records in the same table are not tried.
4. Mode 0 also refuses an airborne or attached owner. Mode 1 refuses only an
   owner in a reaction or a protected action (`+6BE & 0x1C`).
5. `install_action` replaces the player process with the entry. Most entries set the
   lock 800BF308. `special_transfer` (8004AA4C) then restarts into one of the
   three bodies at 800A1050. The mode is therefore checked after the test.

| Input (facing right) | Test | Power tier | Mana needed | Spent in the test |
|---|---|---:|---:|---:|
| down, right, HK | 8004A434 | 3 | 0 | 0 |
| down, left, LK | 8004A4A4 | 3 | 0 | 0 |
| down, right, LP | 8004A304 | 1 (4 in the air) | 0x20 | 0 |
| down, left, LP | 8004A22C | 5 | 0x60 | **0x60** (also refused in stage 1 and within 0x140 ticks) |
| down, right, right, HP | 8005A9AC | 8 | 0x80 | 0 |
| right, left, left, HP | 8004A684 | 9 | 0xA6 | **0xA6** |

Slide and super slide are chords, not records. They need back plus exactly
LP + LK + Block (slide) or HP + LP + Block (super slide), tiers 2 and 7,
and 0x40 ticks since the last slide.
Two tests spend mana before the entry is installed. If the mode check then
refuses the owner, the mana is already gone. This is a reading of the
call order. It was not checked in a running game.

### Combat, reactions and combos

* **Strike.** 800AF340 gives each kind a list of pointers to 16-byte records: box,
  reaction, block, damage, chip, flags and experience. Neither the list nor its
  callers hold a count.
* **Reaction.** 800A1190 is one array. Entries from 0x40 up are the block table 800A1290. Most
  entries call `reaction_preamble` (80053028), which selects action 0x503 or
  the block state, cancels attachments, runs a kind hook and picks the ground or
  airborne path.
* **Kind hooks.** 800A132C (block) and 800A13A4 (hit) hold a word per kind and are
  **all zero** in the stock game. The preamble calls any non-zero entry. This is an
  unused extension point.
* **Counters.** `+6CC` counts combo hits for the award and the corner pushback.
  `+6CA` counts blocks and light hits, and ends a streak.
* **Combo.** `combo_run` (8004D4C0) reads 16-byte steps with alternatives.
  A step can name a condition, end the chain, or start a process through
  animation 0x1111. Enemies skip the input match and wait four ticks.
* **Throw.** 800A1540 holds a routine per kind. The victim ends in a release
  process that applies the damage.

### Actor ownership

| Link | Meaning in these systems |
|---|---|
| `+63C`, `+640` | Opponent actor and controller, set by strike processing |
| `+648` | Paired presentation actor, such as a weapon or staged projectile |
| `+650` | Companion actor for paired animation |
| `+68C` | Owner of an input process |
| `+6BE` | Bit 0 player control, bit 2 taken by a reaction, bit 4 protected action |

Class 0x700 is a player projectile and 0x800 an enemy one. The Ice
tests refuse while any class 0x700 controller exists, so the player has one
live projectile at a time. A staged projectile is owned by the
attacker until released. A reaction that interrupts the attacker must
remove it, and the common reset (80053520) calls `actor_remove_attachments`.

## Kind-indexed data

Thirty kinds exist. The [catalog](sigma2-catalog.md#kind-indexed-tables-hexadecimal-values)
prints every value.

| Data | Address | If missing |
|---|---|---|
| Resource package slot | 800A0324, 800B14C0 | actor has no file |
| Normal, frozen and defeat palette offsets | 800B13D0, 800B1448, 800B1538 | wrong colors |
| Depth, floor offset | 8009F748, 8009FACC | wrong placement |
| Idle, walk and sweep timing | 8009F84C, 8009F86C, 8009F8E4, 8009FB8C | wrong pace |
| Traits | 8009A644 | all traits clear |
| Strike list | 800AF340 | **null read** (kinds 7 and 0x19) |
| Throw | 800A1540 | **jump to zero** |
| Combo roots | 800A1060, 800A10D8 | opener without a chain |
| Press handlers | 800A09C4 rows | no specials |
| Decision lists and kind process | Sigma tables, 8009A73C | enemy control only |

## Recommended character-framework interfaces

These are proposals for a later framework, not stock structures. Each one
maps to a stock mechanism described above.

| Interface | Contents | Stock seam | Confidence |
|---|---|---|---|
| **Character descriptor** | Kind, package, palettes, placement, timing, traits | The kind-indexed tables | High: decoded |
| **Animation bank** | Primary slots 0–64 and the secondary table, with the engine slots above required | 8002FE54, 80030E98 | High for selection. Artwork meaning is not reviewed. |
| **Move definition** | Begin mode, action ID, slot, period, strike, poll count, recovery | 8002E978 and 800338E8 | High: executed |
| **Strike list** | Records plus an explicit count | 800AF340 | High for fields. Contact itself depends on 8002BADC. |
| **Combo graph** | Steps, alternatives, conditions, links | 800A1060, 800A10D8 | High: executed |
| **Special command** | Mask, tokens, limit, mode, test, entry | Event rows at 800A09C4 | High: executed |
| **Special body** | Begin, own the lock, stage, release, finish | 80049F90, 800BF308, 800328FC | Medium: read |
| **Reaction set** | Existing index, or a new process entered through 80053028 | 800A1190, 800A132C, 800A13A4 | High for stock entries |
| **Throw** | Range, paired animation, release process, damage | 800A1540 | High: executed |
| **Enemy policy** | Decision lists per kind | Sigma tables | High for selection |

Rules the framework should enforce:

1. **Validate every index when building.** The stock code has no bounds checks for
   strike, slot, move, reaction or throw indices.
2. **Give every kind a complete row in every table.** Reject a build with a gap.
3. **Separate the test from the payment.** Check tier, mana and state first and
   spend in the entry. The stock clone and full-mana tests do not.
4. **Treat installation as cancellation.** Every body needs a cleanup path that
   works when a reaction replaces it at any wait.
5. **Never return from an installed entry.** End in `action_exit` or a restart.
6. **Keep the request map and the lock consistent.** A special that leaves the
   empty map or 800BF308 set leaves the player without input.
7. **Keep player and enemy policy apart from the move.** Moves should ask
   `controller_is_player` only where input is read.

For SMRE, the special command, move definition and special body
are the natural output targets, since they need no change to the state machine.
Existing Wiki work on the component catalog already targets several
of the same routines.

## Coordination with Omega XIV

Omega XIV (PR #164, open at the time of writing) owns 8002BADC, its wrapper 8002BA04
and the Ice Clone contact 80059D6C. Sigma II changes no source body, and has
no ledger row or new name for those three.

XIV's trace shows that the wrapper's query mode is **not** free of side effects.
A kind 0xC opponent in the right state can start an effect on a query. A framework
must not use mode 1 as a harmless range check.

## Hazards found

| Hazard | Evidence |
|---|---|
| Reaction subtypes 3 and 4 on kind 0x1D jump to 0x01010101 and 0x00010101. Reactions 0x17, 0x33, 0x34 and 0x3F pass subtype 4. | Decoded and executed. In stock, only kind 0xB records select 0x33, 0x34 and 0x3F, and none selects 0x17, so a player strike never does. |
| Sixteen of the 25 entries at 8009FB08 are zero. `player_run_move` then loops without yielding. | Decoded and read |
| Zero throw entries for twenty kinds | Decoded |
| 800A0FC0, the shot palette list, is only valid for kinds 0x15–0x18. Its other indices overlap neighboring data. | Read |
| The slides and the player records are reached through kind 4 rows only | Decoded |
| The Ice tests search for class 0x700 anywhere. A second player-class projectile type would block Ice, and the reverse. | Read |

## Corrections to earlier statements

* 800349C0 was partial with an unknown result. It reports whether the player is
  rendered under 0x50 pixels tall. The callers use this as a crouch test.
* `player_process` was partial. Its 25 slots now have readings, because the
  routines it calls are identified. A valid request is still an assumption of the jump.
* Moves 16, 17, 18, 22 and 23 of 8009FB08 had no labels in Sigma. The request
  map and the button tables identify them as the high kick, low kick,
  roundhouse, uppercut and sweep.
* `TriggerRecord.mask0` and `mask1` are allowed buttons, not required buttons.
* The Wiki's [function registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md)
  attributes 800498A8 to Quan Chi. The decision lists select it for kind 0x1C,
  which the same Wiki calls Sareena. Kind 0x1B has its own attacks at
  80044BEC–80046834. The Wiki was not changed.

## Outstanding dependencies

| Dependency | Effect | Owner or next step |
|---|---|---|
| 8002BADC, collision body | Strike flags and box rules are read through the wrapper only | Omega XIV |
| 80044CB4, 800453C8, 80046C94 | Three kind 0x1B attacks. Their decision wrappers stay partial. | Matching |
| 8004BD28 | Body of the full-mana special | Matching |
| Trait bits 8009A644 | Individual bits are described by use, not named | Semantic follow-up |
| `+6BE` bit 3, combo conditions 2, 5 and 8 | Bit 3 lets a reaction end the punch chain through 800C1F68, but its writer is unknown. The conditions have no gameplay label. | Semantic follow-up |
| Runtime confirmation | Mana loss on refusal, interrupted staged projectiles, hooks | Owner-assisted tests |

The 23 partial rows state their own limits. Most have no recognized stock
caller or depend on an overlay. PS1 was not used. No question
here needed it.

## Reproduction

```sh
. .venv/bin/activate
PYTHONPATH=tools python3 tools/sigma2_characters.py "$ROM"
PYTHONPATH=tools python3 tools/sigma2_characters.py "$ROM" --part catalog --markdown
PYTHONPATH=tools python3 -m unittest tests.research.test_sigma2_characters -v
python3 tools/semantics.py
make n64-check ROM="$ROM" ULTRA=../ultralib PREVIOUS=<intake functions-O2.json>
```

The media-free tests cover the record decoders. The rest needs the private N64
image, which is not committed.

## Verification

The PR records the results for the tested tree: `make n64-check`, `make test`,
the semantic, dashboard and tracker checks, and the register ledger.
