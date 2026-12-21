# Operation Delta: the player dispatch at 80028F3C

Research only. The routine stays in assembly and no metric changes. Addresses
are global N64 USA Rev. 0. Selector values are decimal unless written in hex.

```sh
make                       # build/*.s listings for the contract census
python3 tools/dispatch_contract.py --rom "$ROM"
python3 tools/label_dispatch.py "$ROM" experiments/delta/player_dispatch.c \
    --ld experiments/delta/links.ld
PYTHONPATH=tools python3 -m unittest tests/toolchain/test_label_dispatch.py
```

## Result

1. **The unguarded jump is a GCC computed goto, not a switch.** In the
   tested fixture, GCC 2.7.2 compiles a dense C `switch` to a bounds test
   (`sltu; beq default`) and a `.rodata` vector. A static array of label
   addresses with `goto *actions[request]` produces neither: the jump is
   unguarded and cc1 places the initialized array in `.data`. That is the
   stock form exactly. The fixture covers one dense switch, not every
   `switch` form. See "Entry form" below.
2. **A range proof isn't needed to match the routine.** Earlier campaigns
   ([PR 136](https://github.com/smeagol44/MKMSZ-Decomp/pull/136),
   [handoff](../../omega-handoff.md)) treated a proof that the selector stays in
   0–24 as the gate for production, because a `switch` would add a guard
   that the original lacks. The computed goto keeps the original unguarded
   behaviour, so production adds no guard and no default case. This removes
   a compiler-form obstacle only. It says nothing about the production
   semantics of the selector: computed stores, aliasing and stale state are
   still open, and the range question still matters for them.
3. **Structured C for the whole 8,480 bytes** compiles to the stock entry
   sequence and vector form. It is 8,432 bytes long, with 242 instruction
   edits against the ROM (down from 496 for the first m2c-based draft). It
   is in [experiments/delta](../../../experiments/delta/player_dispatch.c), with no
   manifest row.
4. **Selector contract.** Every recognized direct write and constant
   argument on current main yields a value from {0–18, 20–24}, and every path
   into the jump either consumes the request or bypasses the jump. The dispatcher installs its own input maps, so the
   current map decides which requests the next input event can post. Case 19
   is an internal re-entry label. Details below.

## Entry form

Stock code at 80028F7C–80028FA8 (from build/global.s):

```
lhu   $4, 0x6DC($3)        # request = c->request
...                        # gate 800EEC1C -> 80028FAC (slot 0 code), no clear
...                        # c->field6B0 != 0 -> 8002A6A0, no clear
bne   $2, $0, ...
sll   $2, $4, 2
sh    $0, 0x6DC($v1)       # c->request = 0
lui   $1, 0x800A
addu  $1, $1, $2
lw    $2, -0x5E8($1)       # 8009FA18[request]
jr    $2
```

* No compare against 25 exists. The dense switch in the
  [fixture](../../../tests/toolchain/test_label_dispatch.py) emits one.
* The vector at 8009FA18 lies in resident `.data` (8009A540–800A4410),
  directly after the six input maps at 8009F988–8009FA17. Every global
  switch vector catalogued in `config/switches.tsv` is in `.rodata`, at
  800A9F90 or above. A `.data` vector
  is what cc1 emits for a non-const static label array.
* Inference, not verified: the maps and the label array were probably
  defined in the same translation unit as the routine. Nothing here names
  that unit.

The trial writes the entry as:

```c
static void *actions[] = { &&a0, &&a1, /* ... */ &&a24 };
actor = CUR->actor;
request = CUR->request;
toggle = 0;
if (field_800EEC1C == 0) {
    if (CUR->field6B0 != 0)
        goto held_mode;
    CUR->request = 0;
    goto *actions[request];
}
a0: ...
```

[tools/label_dispatch.py](../../../tools/label_dispatch.py) compiles a trial, links
`.text` at 80028F3C and `.data` at 8009FA18, checks that every vector slot is
an `R_MIPS_32` relocation to local text, and compares both against the ROM.
Since [Operation Delta II](delta2.md) both it and `workbench.py check` use the
reviewed `.data` placement rule in `config/label_vectors.tsv`.

## Selector contract

Run `python3 tools/dispatch_contract.py --rom "$ROM"` for the full listing.
It scans `src/*.c` and the generated listing of every CPU region for direct
writes at +0x6DC, input-history calls and map installations. It stops with
status 2 if a listing is missing or has a line it can't parse, and exits 1 if
any constant producer or reachable map entry is 25 or more.

Scope: this is a textual scan of direct stores and constant arguments. It
does not find computed or aliased stores, copies of a controller record,
writes through stale pointers or runtime changes to the maps. The tables
below are limited the same way.

### Consumer

| Entry condition | Path | Request |
|---|---|---|
| `field_800EEC1C != 0` | slot 0 code at 80028FAC | kept |
| gate clear, `c->field6B0 != 0` | held mode at 8002A6A0 | kept |
| otherwise | `vector[request]` | cleared first |

80028F3C is the only direct reader of +0x6DC in the census. `install_action`
(80032CD4) resets the stack, sets `wait_ticks = 1` and clears `field6DE`, but
leaves the request alone. Input history and both assembly producers install
80028F3C right after the store. Most C stores are followed by an install or
a resume too, but that wasn't checked site by site.

### Recognized direct producers on current main

| Producer | Values |
|---|---|
| C stores `->request = K` (35 sites) | 0 (21), 1 (4), 16, 17, 18, 20, 21, 22 (4) |
| Assembly, Earth 802EF684 | `sh $16` in the delay slot of `jal install_action`; `$16 = 0x16` at 802EF5E0, no other write to `$16` in between |
| Assembly, Fortress 802EED58 | `sh $0` in the delay slot of `jal install_action` |
| `controller_clone_alloc`, `fighter_start_dispatch` | 0 before first entry |
| Input history 800155C0, 34 matched callers | `map[id]`, ids 0–11 only |

No direct `sb` or `sw` at +0x6DC/+0x6DD appears in the remaining assembly.

Input history writes only when all of these hold: `mode == 1`,
`field_800EEC1C == 0`, `map[id] != 0`, the target controller's
`action != 0x502` and `!(*input & 2)`. Side 0 reads the map pointer at
802E7DFC and writes `g_player_controller`. Side 1 reads 80291C08 and writes
the controller at 802ECD90. `actor_set_input_map` (8002B05C) picks the
pointer by comparing the actor with `player_actor`.

### Maps decide the next request

| Map | Values for ids 0–11 | Installed by the dispatcher at |
|---|---|---|
| 8009F988 | all 0 | start of each action body (18 sites) |
| 8009F9A0 | 2, 2, 0, 3, 3, 0… | 8002AFC4 (fall loop) |
| 8009F9B8 | all 0 | 8002A6CC, 8002A804, 8002ADD0, 8002AE54 (held mode) |
| 8009F9D0 | 4, 5, 6, 7, 8, 0…, 24 | 80029980 (slot 18, action 0x302 loop) |
| 8009F9E8 | 9, 10, 11, 12, 13, 0…, 23 | 80028FB4, 80029028 (slots 0 and 1) |
| 8009FA00 | 14, 14, 0, 15, 15, 0… | 80029878 (slot 16 path) |

The routine is self-sequencing. While an action body runs it installs the
empty map, so input history can't interrupt it. The idle loop accepts 9–13
and 23, the 0x302 loop accepts 4–8 and 24, the fall loop accepts 2 and 3,
and held mode accepts nothing. The 70 installation sites outside the
routine also pass one of the six constants.

### Why slot 19 has no producer

800299E4 (slot 19) is the exit of the action 0x302 loop. It is reached by
falling out of that loop at 80029978 and by explicit branches at 80029A8C
and 8002A5C8. Slots 0, 1, 6, 11, 16, 17, 18, 20 and 21 are also internal
branch targets. Their labels double as vector entries, so a missing external
producer doesn't make a slot dead.

### Replacement and restart

* A new controller record starts with request 0 (`controller_clone_alloc`,
  controller.c). `fighter_start_dispatch` also writes 0 before it resumes
  at 80028F3C.
* A request posted before a gated or held entry stays in the record until
  a later entry takes the third path. Input history can't post while the
  gate is set, and held mode installs an empty map, so a pending request
  there must have been written before the gate or held flag was set. The
  two gate setters (earth_encounter_gate.c, fortress_lifts.c) write 0 to the
  request together with the gate. This is a static reading. No run has
  observed it.
* Side 1 writes through 802ECD90 with no null check, and side 0 checks
  only that `g_player_controller` and `player_actor` are nonzero. A stale
  or freed controller pointer there is controller-lifetime work for Omega
  XI. If a freed record is reused, clone_alloc clears its request, and only
  80028F3C ever reads it.
* Hypothesis: the map pointers at 802E7DFC and 80291C08 may start at zero.
  If so, an input event before the first map installation would fault in
  input history instead of reaching the jump with a bad selector.

## Remaining blockers

**Build support (resolved by [Operation Delta II](delta2.md)).** The
reviewed rule in `config/label_vectors.tsv` and `tools/label_vectors.py`
links the unit's `.data` at 8009FA18, verifies the 25 words against the
stock digest and rebuilds them as relocated data inside resident `.data`.

**Compiler residue (242 edits).** Main causes, measured on the trial:

* A distance test where the ROM reloads `g_current_controller` and the
  actor for the y comparison, and CSE in the trial reuses them.
* `SAVE_DISTANCE` near 8002966C. The ROM schedules it early with the
  controller in `$v0`. The trial's copy is cross-jumped into the stop path.
* Register order in `(u16)func_8002B948(...) == 0x4000`, in
  `controller_wait((arg0 & 0xFFFF) == 0x8000 ? 16 : 8)` and in
  `(u16)in` tests (ROM `in` in `$v0`, the masked copy in `$v1`).
* In the fall loop, GCC moves the 0x1000 arm after the loop and cross-jumps
  `fall_left` with the in-loop velocity arm. The ROM keeps the arm inline
  with `j 8002AF70`. Small cc1 fixtures move such blocks every time, so the
  original statement shape is still unknown.
* Facing-flip copies (`$v0` from `$s3`) and an actor/held swap between
  `$s2` and `$s3`. Fixing the copies with a temporary made the swap worse
  (255 to 328 edits).

A 40-minute decomp-permuter run (-j3) on the trial found no real gain. Its
best results replaced a constant with `(unsigned char)0x4000`, which changes
behaviour, or added unused temporaries.

GCC behaviour that helped, useful for other large GCC routines:

* Loop-invariant hoisting into saved registers happens only for C loop
  statements. A ROM loop with constants rematerialized inside it was a goto
  loop.
* A top test with a `j` back at the bottom is `for (;;) { if (...) goto/break; }`.
  A bottom conditional back-edge is `do { } while ()`.
* `i = 4 - i; while (i-- > 0)` reproduced the counted step loops in held mode.
* Reusing one pointer local for the controller in sibling arms
  (`other = CUR; other->field68C = ...`) fixed per-arm stores.

## Next steps

1. ~~Add a reviewed `.data` label-vector placement rule.~~ Done in
   [Operation Delta II](delta2.md).
2. Split the trial at the vector labels and work slot bodies separately with
   `tools/order_search.py`, starting with the fall loop and the distance test.
3. For semantics, watch +0x6DC and both map pointers in a running image
   across controller replacement and restart, as PR 136 proposed. That
   is what can rule out computed stores, aliasing and stale state. The
   static census above says which values to expect at each point.

## Provenance

* Stock bytes, listings and map contents come from the N64 ROM through the
  repository's layout tools. No ROM data is committed.
* The PS1 dispatcher at 8003A674 and the Trilogy MKJOY.O procedure were
  compared in PR 136. Its findings are now in the
  [engine study](../../research/midway-contracts.md#player-request-dispatcher). This campaign used neither, and no PS1 finding is
  transferred here.
* The trial's field macros are offset views from the target code. They are
  not recovered names or types.
