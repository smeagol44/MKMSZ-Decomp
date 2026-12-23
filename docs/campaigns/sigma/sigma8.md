# Operation Sigma VIII · Identity

*23 December 2026. Baseline e481dd1a, after Omega XVIII and Prometheus II.*

The recovered source now says what it does. Functions, shared globals, record
fields and files have names that state a purpose we can show. Where the
evidence stops, the number stays. No matched byte changed.

| Measure | Before | After |
|---|---:|---:|
| Functions with a descriptive name | 1,634 | **2,295** |
| Functions named by address | 740 | 79 (1,000 bytes) |
| Established reviews | 2,057 | **2,290** |
| Partial reviews | 317 | 84 (1,432 bytes) |
| Shared globals named by this campaign | – | 261 |
| Record fields named by this campaign | – | 217 |
| Source files | 1,296 | 878 |
| Files with a single function | 1,098 | 611 |

In all, 806 functions changed their name: 661 had only an address and 145 had
a name that was wrong, vague or not the library's own.

## What a name claims

A descriptive name is this project's choice. It is not a recovered MKMSZ
symbol, and no original symbol table exists. The Nintendo library is the one
exception, explained below.

* A name states the verified operation. `enemy_land_with_punch_within_116`
  says what the code does and not what a designer called it.
* A kind number becomes a character only where the stock fighter table or the
  stage that creates it identifies the kind. Kind 12 is the Fire God, 11 the
  Water God, 8 the Wind God and 0x1B Quan Chi.
* An empty function in a table is named for its slot, such as
  `wess_idle_command_11_stub`. An empty function that nothing refers to keeps
  its number.
* Units belong in the name when they matter, as in `wess_mute_release_ms`.
* A field takes a name only in the record where its use was read. The same
  offset in another record is a separate question.
* Where a file views one address with two types, the second view keeps its
  number. The compiled code can depend on that view.

[semantic-identifiers.tsv](../../../config/semantic-identifiers.tsv) lists every
global and field with its old spelling. [globals.tsv](sigma8/globals.tsv) lists
which functions assign and which only use each global, so a reviewer can go
straight from a name to the code that supports it. 26 of the 261 globals are
library data that only assembly and the SDK build use.

## Code that nothing refers to

Many partial reviews had the same limit: no caller was known. That can be
measured. [entry_references.py](../../../tools/entry_references.py) searches the
resident image and all eight overlay files for a jump, an address word or a
LUI pair that forms the start of each function.

**402 of the 2,374 functions (51,532 bytes) have no recognized reference.** Of
these, 336 have none at all and 66 are used only by the others. The list is in
[unreferenced.tsv](sigma8/unreferenced.tsv).

A missing caller is not a missing meaning. A complete loop with known callees
and known fields has a purpose that can be read from its body. Such rows are now
established, and their limit still says that no reference was found. Rows stay
partial when the body itself is empty or its values have no known meaning.

This scan has a clear direction. A pointer in a table that nobody reads still
counts as a reference. An address that the program computes in another way
would be missed. So the list means "no recognized reference" and never "dead".

## What the reading settled

* **Fighter spawns.** The kind-12 family is the Fire God's defeat, including its
  fragments and rising effects. Wind and Fire each start their boss from their
  own stage setup. The two general spawn processes for them are unreferenced.
* **Actor flags.** Flag 0x20 hides the sprite, 0x2000 draws it blended and 0x100
  takes it out of the separation pass. The old names repeated the bit values.
* **Sound driver.** The game's WESS driver has two command tables, one for
  sequences and one for sampled voices. Reading both side by side named every
  empty entry by its command. Commands 10, 11 and 16 are ignored by both.
* **Water.** The class-2 contact is an enemy that stands in the water.
* **Fortress.** Collision box 23 is moved in front of or behind the boss. It is a
  block, not a trigger.
* **View and camera.** Divisor and scale each have a target, a duration, an
  override and a default. That names twelve globals at once.

### Corrected names

[semantic-corrections.tsv](../../../config/semantic-corrections.tsv) has 146 rows,
132 of them library routines. One of those, `osCreateMesgQueue`, had only an
address before, so it already counts among the 661. The other 145 rows replaced a
descriptive name, which gives the 806 changes above. The 14 outside the library:

| Address | Old name | New name | Reason |
|---|---|---|---|
| 800288E0, 800288FC | `actor_set_2000`, `actor_clear_2000` | `actor_enable_blending`, `actor_disable_blending` | The draw code picks blend mode and strength when the flag is set |
| 8002891C, 80028938 | `actor_set_20`, `actor_clear_20` | `actor_hide`, `actor_show` | The sprite pass skips actors with the flag |
| 80028958 | `actor_shift_x_with_kind_11_wrap` | `actor_shift_left_with_water_god_wrap` | It only subtracts, and kind 11 is the Water God |
| 80040D08, 80040FEC, 80040BC8, 80040A4C | `run_kind12_defeat` and its three helpers | `fire_god_run_defeat`, `fire_god_run_defeat_effect`, `fire_god_emit_fragments`, `fire_god_run_fragment` | Kind 12 is created by the Fire God setup |
| 802F11F4 Fortress | `fortress_watch_kind_1b_health` | `fortress_watch_quan_chi_health` | Kind 0x1B is Quan Chi |
| 802EFD2C Fortress | `fortress_place_trigger_23` | `fortress_place_block_23` | Record 23 is a collision box |
| 802F26EC Water | `water_update_type_two_contact` | `water_update_enemy_in_water` | See above |
| 800798A8, 80079A00 | `title_menu_run`, `title_menu_choose_start` | `stage_save_menu_run`, `stage_save_menu_ask` | [Sigma VII](sigma7.md) showed that this is the save menu between stages |

## Library names

Omega XVIII identified 132 routines that this project holds as C and that are
part of the Nintendo library. They now use the library's names, for example
`alSynNew`, `osMotorInit` and `_Printf`. The evidence is
[sdk_overlap.tsv](../../../config/sdk_overlap.tsv).

These names come from the published 2.0I sources. The game holds a slightly
older revision, so one of them could have been spelled differently. Seven
routines keep a prefix because their plain names collide with the host's C
library or a compiler builtin: `libc_strlen`, `libc_memcpy`, `libc_strchr`,
`libc_sprintf`, `libc_ldiv`, `libc_lldiv` and `libultra_assert`.

## Source files

A folder named `unclassified` held 292 files, and most files held one function
and were named by it or by an address. Functions are placed one by one at link
time, so a file can hold a whole topic. Neighbors that share a subject now
share a file, such as [quan_chi.c](../../../src/n64/resident/combat/quan_chi.c).
Each file starts with one line that says what it is about.

* The Nintendo library lives in `resident/libultra`, one file for each routine.
* The game's sound driver lives in `resident/audio/wess`.
* A file stays alone where its compiler profile or its switch table needs that.
* Every moved function has a row in
  [unit-migrations.tsv](../../../config/unit-migrations.tsv) with its digest.

A group was only accepted when the compiler gave each function the same
instructions as before the move.

## Names that change again

Until now a function could be renamed once, so a wrong name was permanent.
`rename_function.py --correct` replaces a descriptive name when it has evidence,
and [semantic-corrections.tsv](../../../config/semantic-corrections.tsv) keeps
the old one. The numeric label, the digest and the address never change, and
older history records still validate.

## Bringing another branch along

Code written against the old names is updated with one command:

```sh
python3 tools/rename_identifiers.py --port FILE_OR_FOLDER ...            # shows what would change
python3 tools/rename_identifiers.py --port FILE_OR_FOLDER ... --apply
```

It replaces function names, globals and those numeric fields that belong to a
single record, and it lists what a person has to check. It cannot see members
of the shared [actor header](../../../src/n64/include/actors.h) that had a word
as their old name. Change these by hand: `phase` is now `velocity_y`, `step` is
`acceleration_y` and `records` is `arg1`.

This was tried on 160 randomly chosen files from before the campaign. After the
command alone, 125 compiled and matched again. The other 35 stopped only at
record members, which the compiler names one by one.

The native build, its lifter tables and its tests in this repository already use
the new names. The lifter itself was not changed.

### One function fewer runs natively

The lifter now takes 2,337 functions and leaves 42 to the interpreter, against
2,338 and 41 before. The one that changed is `player_stage_second_actor`
(8004CEA4). It calls `projectile_stage_actor` with one of its four arguments.
Both now live in `ice_specials.c`, so the lifter sees the full definition and
rejects the call. That is the safe answer, because the original reads whatever
the other three registers hold. Nothing in the stock image refers to the caller.
A native version would have to establish those three values first.

## Limits

* 84 reviews are partial. 78 of them have no recognized reference and most are a
  few bytes long. Playing the game is unlikely to settle those.
* 71 of the 79 numeric function names are also partial. Eight are established but
  have no purpose that would make a fair name.
* 1,238 global spellings and 52 member names are still numeric. Most globals are
  used by one or two functions, or are constant tables read by address.
* The two columns of globals.tsv come from the C text. A write through a
  pointer is listed as a use.
* The named fields are not counted as reviewed contracts. The 103 types, 480
  fields and 305 signatures in `config/contracts` are the same facts as before.
* The private Midway archives were not available. Only comparisons already
  recorded in this repository were used, and no name was copied from another game.
* No emulator was run. These are readings of matching code and earlier lab
  results. They do not validate play.

## Verification

* The assembly, mixed and external SDK images equal the original ROM. All 2,374
  matches keep their digests against a report compiled before the campaign.
  Only recorded renames, corrections and moves are accepted as differences.
* The twenty-minute lab replay of Temple through Prison was repeated. Every
  count in `campaign-functions.tsv` is the same. It gained three rows for
  functions that matched after Sigma VI.
* 618 repository tests, the native build and its 16 tests pass. The native
  campaign gives the pinned trace over 37,376 steps. The host platform checks
  compile all 878 files for every 32-bit host.
* The PS1 correspondence tables were rebuilt. Only the names changed.

## Next

1. Name the remaining globals by subsystem. The renderer has the largest group.
2. The [register inventory](../../register-constraints.md) lists 124 functions
   whose source is still shaped by the compiler. That is now the main obstacle
   to readable code.
3. Give the overlays shared record types. Several stages declare the same
   trigger and region records on their own.

## Reproduce

```sh
python3 tools/semantics.py
python3 tools/entry_references.py "$ROM" --check
python3 tools/rename_identifiers.py --uses docs/campaigns/sigma/sigma8/globals.tsv
python3 tools/source_tree.py
make n64-check ROM="$ROM" ULTRA=../ultralib PREVIOUS=/path/to/baseline.json
```
