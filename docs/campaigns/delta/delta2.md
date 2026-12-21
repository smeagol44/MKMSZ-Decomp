# Operation Delta II: `.data` label vectors

Infrastructure only. No function is promoted, no manifest row changes and no
metric changes. Addresses are global N64 USA Rev. 0.

[Operation Delta](delta-dispatch.md) showed that the player dispatch at
`80028F3C` is a GCC 2.7.2 computed goto. cc1 emits its 25-word label vector
in `.data` with no bounds test, and the stock vector sits at `8009FA18` in
resident `.data`. The build had a reviewed rule only for `.rodata` switch
vectors ([Task 10](../tasks/task10-switches.md)), so `native.compile_unit` refused any
unit that emitted `.data`, and `workbench.py check` stopped the trial with
"trial requires a data placement rule". This operation adds a reviewed
`.data` placement rule beside the switch rule and routes every existing
entry point through it.

```sh
make label-vectors ROM="$ROM"        # catalog check + build/label_vectors.tsv
python3 tools/label_dispatch.py "$ROM" experiments/delta/player_dispatch.c \
    --ld experiments/delta/links.ld
python3 tools/workbench.py --rom "$ROM" check global 80028F3C 8002B05C \
    experiments/delta/player_dispatch.c --ld experiments/delta/links.ld
PYTHONPATH=tools python3 -m unittest tests/toolchain/test_label_vectors.py tests/toolchain/test_label_dispatch.py
```

## Result

1. **The trial now links through the production path.** The same
   `native.compile_unit`/`native.link` calls that the mixed build makes place
   the trial's `.text` at `80028F3C` and its `.data` at `8009FA18`. All
   placement and relocation checks pass. The remaining difference is the
   known code residue: 8,432/8,480 bytes, 242 instruction edits, the same
   figures Operation Delta recorded.
2. **Every vector slot is structurally right.** 2 slots are exact and 23 are
   shifted: each C label sits in an aligned instruction run at the place the
   ROM target maps to, so only earlier code moved it. None is unaligned. The
   vector itself needs no further work. Whatever matches the text will match
   the slots.
3. **The catalog row is independently checked against the executable.**
   `label_vectors.py check` reads the 25 stock words through the location
   rule, compares their SHA-256, decodes the stock `lui/addu/lw/jr` chain at
   `80028FA4` back to `8009FA18`, checks that all 25 targets are distinct
   words inside `80028F3C–8002B05C`, that no branch enters the chain and that
   the word after the vector is not a target in the function.
4. **The production baseline is unchanged.** 2,203/2,203 exact, 672,716 /
   811,908 bytes (82.8562%), and the assembly, mixed and external SDK ROMs
   are all identical to the original. Label-vector words would count as
   `relocated_data`, never as `matching_c`. With no manifest row for
   `80028F3C`, nothing is written by the new rule today.
5. **One writable-data dispatch identified.** Of the 45 non-return jumps in
   mapped CPU code, `80028FA4` is the only dispatch through writable data
   that the audited stock inventory identifies. The inventory uses the
   bounded local decoder below, so it is not proof that no other layout or
   code shape could need this rule. See [Inventory](#inventory).

## Implementation

### Catalog: `config/label_vectors.tsv`

```
scope   start     end       site      vector    count  sha256
global  80028F3C  8002B05C  80028FA4  8009FA18  25     3bf803f7…
```

One row per vector: the owning function's half-open extent, the `jr` that
dispatches through it, the vector address, the slot count and a digest of the
stock words. No original words are stored. `tools/label_vectors.py` loads it
and refuses, before any compile:

* a malformed header, field, hex case, count (`[1-9][0-9]*`, at most 512) or
  digest;
* a misaligned start, end, site or vector, or a site outside its owner;
* a global vector outside resident `.data` (`resident_data_1`,
  `8009A540–800A4410`). Resident `.rodata` at `800A9F90` is refused, so a
  `.data` vector can never be placed among the switch tables;
* an overlay vector outside the data tail directly after its own text (the
  switch rule's condition);
* overlap with any interval another rule rebuilds in the same scope: switch
  vectors, GCC doubles, the action selector slots at `8009FB08`
  (`selector_data.SIZE`) and the RSP task descriptor (`rsp_data.graphics`);
* overlap with another label vector, a duplicate site, partly overlapping
  owners, or vectors of one owner that are not contiguous.

### Compile and link

`gcc_data.for_row` returns a function's label vectors in place of switch
tables or doubles. A function may not combine them; one data section per
isolated unit keeps every check exact. `gcc_data.is_label`, `section` and
`verify` route by kind, so existing switch and double units take exactly the
code paths they took before.

* `native.compile_unit` accepts `.data` only when the planned specs are
  label vectors. `label_vectors.single_body` requires one global function and
  only `.data` directives. `vector_words` then reads every cc1 `.data` block:
  each line must be alignment, a symbol label or `@object` type, or a
  `.word` naming a local label, and the count must equal the cataloged slots.
  This closes a gap in the object check: gas pads `.data` to 16 bytes, so up
  to three real zero words would otherwise pass as padding.
* The debug profile (`-g`) runs the same `.data` check on cc1's whole
  output. The swap profile accepts label vectors.
* `native.link` adds `.data 0xVECTOR : SUBALIGN(4) { *(.data) }`.
  `check_profile_object` admits `.data` for label units only and runs
  `check_vector_object`: writable PROGBITS `.data`, one `R_MIPS_32` per word
  against the `.text` section symbol, zero padding, nothing else allocated,
  no common symbols.
* A unit with label specs but no vector is refused ("missing label vector").

### Verification of an exact link

`label_vectors.verify` runs for every matching row at `-O2` (from
`compile_all`), for exact workbench and package trials, and in
`label_dispatch.py`. It requires:

* the linked `.data` at the cataloged vector address;
* every slot relocation to resolve to the linked word, inside the function;
* `.text` references to `.data` to be HI16/LO16 pairs only, in REL order,
  whose addends name a cataloged vector start;
* those relocations to sit on the `lui` and the `lw` (or `addiu`) that the
  decoder finds for that vector's `jr`;
* no branch into the decoded chain;
* the ordered words to match the cataloged digest.

`build.py` then writes the words through `location()`. A new `claim_data`
check refuses any two rebuilt intervals in one region, whichever rule they
come from (switch, double, label vector, selector slots, RSP data).

### Dispatch decoder

`label_vectors.chain` recognizes `lui at,hi; addu at,at,i; lw rX,lo(at);
jr rX` (the stock form) and the hoisted `lui b,hi; addiu b,b,lo; addu
t,b,i; lw rX,0(t); jr rX`. Each step takes the nearest preceding write of its
register in a 12-instruction window. Any instruction it cannot classify,
including MIPS III and coprocessor moves, counts as writing every register,
so the decoder never reports a chain across an unknown write. `bounded`
reports any `sltiu/sltu/slt` in the window and is informational only.

### Diagnostics

`label_dispatch.py` and `workbench.py check` share these exit statuses, so
a caller can tell a refused placement or an invalid trial from a viable
near-match:

| Exit | Kind | Meaning |
|---:|---|---|
| 0 | exact | text and vector stock, `verify` passed |
| 1 | residue | placed and relocated cleanly; text or slot targets differ. Slots are classed exact, shifted or unaligned |
| 2 | infrastructure | `PlacementError`: the catalog, location or link placement refused the unit |
| 3 | trial | the C unit itself: compile error, `VectorObjectError` (extra or missing data words, a slot that is not a local label, wrong count) or one of native's refusals |

## Verification

Run on this branch, based on merged `main` `e27db3e`, in a Linux x86-64
container with the pinned toolchain (`make setup`), the original ROM
(SHA-256 `9c18254a…ffc6`) and ultralib `e24c836`.

| Check | Result |
|---|---|
| `make n64-check` (inputs, census, asm, mixed, external, growth) | passed |
| Assembly / mixed / external SDK ROM | identical, `9c18254a…ffc6` |
| Exact C | 2,203 / 2,203, 672,716 / 811,908 bytes (82.8562%), +0 functions |
| `cmp config/census.json build/census.json` | identical |
| `progress_dashboard.py --check` | passed |
| `label_vectors.py check` | 1 row verified |
| `make test` (media-free) | 275 run, 0 failed, 0 skipped (237 at the last receipt, +6 Delta, +32 here) |
| Trial, `label_dispatch.py` and `workbench.py check` | placement ok; 242 edits; slots 2 exact, 23 shifted, 0 unaligned |
| Trial with `--debug` | same |
| Trial on `main` before this change | refused: "trial requires a data placement rule" |

`tests/toolchain/test_label_vectors.py` adds synthetic GCC 2.7.2 fixtures, with no game
data:

* **Positive.** A five-label computed goto compiles, links at `80028F3C`
  with its vector at `800A0000` and verifies, including through `gcc_data`,
  the debug profile and the swap profile.
* **Wrong catalog values.** `verify` refuses a wrong digest, vector address,
  site, count, start or end.
* **Wrong objects.** A second global, a static local in `.data`, an external
  function in a slot, the function's own address in a slot, trailing zero
  words, a `const` vector (`.rdata`), a switch, `.bss` beside the vector, two
  functions, a unit with no vector, a wrong slot count and a biased index
  (`goto *v[i - 1]`) are all refused.
* **Placements.** Resident `.rodata`, past the end of resident `.data`,
  misaligned, count 0 or 513, site outside the owner, unknown scope, overlay
  text, overlap with the selector slots, the RSP descriptor, an overlay switch
  vector or another label vector, a duplicate site, partly overlapping owners
  and noncontiguous vectors of one owner are all refused.
* **Decoder.** Stock and hoisted forms decode. Return jumps, pointer loads,
  a missing `lui`, intervening `ld`, `mfc1`, `daddiu` or unknown words, and a
  branch into the chain are refused.
* **Classification.** In `label_dispatch.run_trial`, a compile error and a
  unit without a vector are trial errors and an uncataloged owner is an
  infrastructure error. A CLI-level test runs `workbench.py check` on a
  synthetic image and checks exit 0 (exact, verified), 1 (residue), 2 (owner
  extent or placement refused) and 3 (invalid C, extra data word, no vector).
* **Ownership.** `claim_data` refuses overlapping rebuilt intervals.

Mark's review of `f849c42` found that `workbench.py check` exited 1 for every
refusal. It now returns the documented statuses, covered by the CLI test.
An independent audit of the change, run in a separate copy, found no
production regression. It reported the zero-padding gap, the
infrastructure/trial misclassification, incomplete write decoding, untied
relocations and noncontiguous same-owner rows. All five are fixed and covered
above.

## Inventory

`make label-vectors` writes every non-return `jr` in mapped CPU code to
`build/label_vectors.tsv` (not committed). On USA Rev. 0:

| Kind | Sites | Notes |
|---|---:|---|
| `.data` label vector | 1 | `80028FA4` → `8009FA18`, 25 slots, unguarded. Cataloged here |
| `.rodata` switch, cataloged | 36 | 26 resident, 10 overlay data tails |
| `.rodata` switch, hoisted base | 3 | `80000AB4`, `80048F14`, `8004A17C`; base register set outside the window, owned by the switch rule |
| `.rodata`, uncataloged | 3 | `8008DE8C` (owner `8008DC30`, SDK range), `80095958` (owner `80095900`, 84-word run, census hoisted bound) and `8009601C` (exception dispatch, byte-indexed). Deliberate switch-catalog exclusions |
| register jump | 2 | `80095DD8` (`jr k0`, exception vector), `800963F8` (`jr $18`) |

No other writable-data dispatch was identified in this stock inventory. The
decoder is local and bounded (see [Dispatch decoder](#dispatch-decoder)), so
this is a finding about the audited code shapes, not a proof. Two
cataloged switches still have no C owner (`80030584` in `800304C0`,
`8005EFE4` in `8005EF5C`); they use the existing `.rodata` rule and are
outside this operation's scope. The scanner reruns on any new layout and will
list a new computed goto as `data`/`tail` and `uncataloged`.

## Limitations

* One data section per unit: a function may not mix label vectors with
  switch vectors or doubles. GCC would put those in `.rodata`, beside the
  vector in `.data`. Supporting the mix needs two output sections and a
  combined object check.
* A biased index (`goto *v[i - 1]`) folds the bias into the HI16/LO16
  addend. Both `verify` and the decoder refuse it. A `bias` column would be
  needed.
* Global vectors are limited to `resident_data_1`. `resident_data_2`
  (after the file table) may also be `.data`, but nothing here establishes
  that, so it is refused.
* Overlay data tails mix `.rodata` and `.data`. The location rule accepts
  the tail as the switch rule does, and the catalog row and ROM check decide
  which words are the vector.
* The decoder follows a straight-line window. It refuses a chain that any
  branch enters, rather than reasoning about joins.
* For a nonmatching manifest row, the object check runs only through the
  debug and swap profiles, the workbench and `label_dispatch.py`, as with
  switch vectors. Nonmatching bytes are never written to a ROM.
* `promote.py`, `batch.py` and `unlinked.py` still call `compile_unit`
  without placement specs, so a label owner fails closed there with "requires
  a data placement rule". workpkg compiles through `gcc_data.for_row` and
  gets the rule. Its debug-table bookkeeping still lists switches only.

## Next steps

1. Resume player-dispatch matching on the [trial](../../../experiments/delta/player_dispatch.c)
   with `workbench.py check` or `label_dispatch.py`. Placement is no longer
   a blocker. Start with the residue that Operation Delta listed (the fall
   loop and the distance test) and split at the vector labels with
   `tools/order_search.py`.
2. When the text matches, add the `80028F3C` manifest row. `compile_all`
   then runs `verify`, and the mixed and external builds rebuild the 100
   vector bytes as relocated data. Run `make n64-check`, which now includes
   `make label-vectors`.
3. The selector's semantics (computed stores, aliasing, stale state across
   controller replacement and restart) are still open, as
   [Operation Delta](delta-dispatch.md) records. Promotion still needs that
   evidence and the usual review.
