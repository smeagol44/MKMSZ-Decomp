# Operation Delta VI: first native foundations

Research and host-side experiments only. No file under `src/`, no manifest
row, function, byte, layout or build input changes. The base is merged `main`
at `097d355` (Prism I, [#160](https://github.com/smeagol44/MKMSZ-Decomp/pull/160)).
This is not a native port and not the start of one. Every result below is a
bounded experiment on Linux x86-64 and i386. None of them is a percentage of a
native port, and they must not be added up into one.

## Result

1. **The Delta IV baseline holds on `097d355`.** Sigma, Delta V and Prism I
   changed no source, and the host probe, the object audit and the fixtures
   reproduce Delta IV exactly: 1,288 units, 18 rejected at `-m32` and 979 at
   `-m64`, 113 and 982 host object failures.
2. **Five unmodified production units now run on a host and match their
   established contracts.** `engine_math.c`, `segment_wp_80015ea4.c`,
   `segment_wp_80015f80.c`, `random_threshold.c` and `vector_root.c` hold
   seven exact functions: the six routines of Sigma's random generator
   and Omega's vector root. Compiled as they are and linked with a small
   harness, they agree with Sigma's own `RandomModel` and with the vector-root
   contract on all 465 compared lines in all 11 configurations, including
   AddressSanitizer and UBSan. This is the first production code executed and
   behavior-checked on a host. It says nothing about the N64 build itself.
3. **Four synthetic fixtures pass in all 11 configurations** (GCC 13.3 and
   Clang 18.1, x86-64 hosted, i386 freestanding, -O0 to -O2, sanitizers, an
   FMA target). 8 of 8 deliberately broken variants are caught.
4. **Guest addresses should be distinct fixed-width types resolved at a
   checked boundary.** Struct wrappers reject 5 of 5 misuse patterns at
   compile time. Plain typedefs accept all 5. A host pointer stored in a
   32-bit word survives in 0 of 6 cases in a normal x86-64 build, and in 6 of
   6 when the build is not position-independent or is 32-bit. The shortcut
   fails only in some builds, so a passing test does not show it is safe.
   Widening words to `uintptr_t` doubles a 24-byte record to 48 bytes.
5. **A guest address cannot detect reuse of the same storage.** In the same
   scenario, address identity reads the replacement object silently, which
   is what the target would do. Generation-checked handles report the stale
   reference. A host verification layer should report such events and leave
   the outcome alone until evidence says what the game does.
6. **Presentation rate does not change the simulation when time and input
   are explicit.** With an integer accumulator and input latched on
   simulation ticks, the 300-tick trace is identical at 30, 60, 75, 120, 144,
   240 and 1,000 Hz and on a jittered schedule with a 500 ms stall.
   Latching input per presentation frame gives 4 different traces over the 8
   schedules. A floating-point accumulator executes 299 ticks instead of 300
   at 144 Hz in double precision, and at 75, 144 and 1,000 Hz in single precision.
   Under x87 the counts change again.
7. **Floating point depends on the evaluation mode.** x87 (gcc and clang at
   i386) and FMA contraction (clang at x86-64-v3) each change the last bits of
   a 2,000-term single-precision chain. The other 8 configurations reproduce
   IEEE binary32 exactly, including a gcc x86-64-v3 build that fused two
   multiply-adds without changing these results.
8. **The MKMSZR placement generator is already portable.** A C
   implementation of its SHA-256 Fisher-Yates step reproduces
   `mkmszr.global_generation.candidate_permutation` for 12 of 12 seeds and
   attempts, in every configuration. The rules and the patching are already
   separate modules. Item identity is still derived from N64 record bytes and
   callback addresses, so an integration on another platform needs a
   per-platform mapping table.
9. **The project is ready for a larger pilot of production-unit host tests,
   not for a native engine pilot.** See §8.

## Reproduce

From the repository root with Python 3.11+, host GCC and, optionally, Clang:

```sh
make delta6-experiments                          # runs portability-audit first
python3 tools/delta6.py --randomizer ../MKMSZ-Randomizer   # adds the MKMSZR comparison
PYTHONPATH=tools python3 -m unittest tests.test_delta6 -v
```

Output goes to `build/delta6.json`. No ROM, image or private media is read.
The MKMSZR comparison reads only that repository's Python source.

## Baseline

| Measurement on `097d355` | Value | Method |
|---|---|---|
| Exact functions | 2,253 | `progress_dashboard.py --check`, no change since Omega XIII |
| Matching bytes | 721,472 / 811,908 mapped CPU (88.86%) | same |
| Translation units | 1,288 | `tools/portability.py`, GCC 13.3 |
| Rejected units | 18 at `-m32`, 979 at `-m64` | same |
| Host object failures | 113 at `-m32`, 982 at `-m64` | `portability_audit.py --objects` |
| Unit tiers | 249 no diagnostic, 498 layout only, 541 other | same |
| Layout probe, host only | 168 types; 70 differ between `-m64` and `-m32` | `layout_probe.py --no-target` |
| Delta IV fixtures | all pass, both hazards and the negative control reproduced | `portability_experiments.py` |

The three ROM builds were not rebuilt (see Verification). The layout probe ran
without the pinned `cc1`, so its comparison is host against host.

## 1. Experiments and results

All fixtures are in [experiments/delta6](../../../experiments/delta6). Each prints
"key value" lines. [delta6_oracles.py](../../../tools/delta6_oracles.py) produces
the expected lines independently. For the random generator and the
dispatcher it executes Sigma's and Prism I's own pure models, extracted from
their tools with `ast`, so the Unicorn and ROM imports of those tools are not
needed. [delta6.py](../../../tools/delta6.py) builds every fixture in every
configuration and records each level separately (§7).

| Fixture | Contract and source | Lines compared | Configurations passing |
|---|---|---:|---|
| components | MIPS arithmetic; Sigma generator; Prism I waits, phase, rate, latency; Omega vector root; endian codec; handle lifetimes | 1,799 | 11 of 11 |
| addr_model | §2 address and memory contract | 24 | 11 of 11 |
| timing | §4 fixed simulation, independent presentation | 9 | 11 of 11 |
| seedplace | §5 seeded placement and MKMSZR compatibility | 28 | 11 of 11 |
| production_probe | five unmodified `src/` units against the same oracles | 465 | 11 of 11 |
| float_probe | IEEE binary32 per operation (not strict) | 303 | 8 of 11 equal, 3 differ in 1 line |

| Configuration | Compiler and flags | Pointer bits |
|---|---|---:|
| gcc-m64-O2, -O0 | GCC 13.3, `-std=c11` | 64 |
| gcc-m64-nopie | `-O2 -fno-pie -no-pie`, objects below 4 GiB | 64 |
| gcc-m64-asan-ubsan | `-O1 -fsanitize=address,undefined -fno-sanitize-recover=all` | 64 |
| gcc-m64-v3-gnu | `-std=gnu11 -O2 -march=x86-64-v3` (FMA, contraction allowed) | 64 |
| clang-m64-O2 | Clang 18.1, `-std=c11 -O2` | 64 |
| clang-m64-ubsan-trap | `-O1 -fsanitize=undefined -fsanitize-trap=undefined` | 64 |
| clang-m64-v3 | `-O2 -march=x86-64-v3` | 64 |
| gcc-m32-free-x87, -sse | `-m32` freestanding, x87 or `-msse2 -mfpmath=sse` | 32 |
| clang-m32-free | `-m32` freestanding | 32 |

The host has no 32-bit C library or libgcc. The i386 configurations are
static freestanding executables that write through `int 0x80`, with the
compiler helpers supplied in [emit.h](../../../experiments/delta6/emit.h). They ran
on the x86-64 kernel. Fixture logic is identical in both profiles. Only the
output layer differs.

Mutants, each built with gcc-m64-O2, must fail:

| Define | Broken rule | Lines differing |
|---|---|---:|
| `DELTA6_MUTANT_SRAV` | arithmetic shift done as a logical shift | 133 |
| `DELTA6_MUTANT_RNG_FLOOR` | `random_seed` with floor instead of truncating division | 20 |
| `DELTA6_MUTANT_WAIT_NOWRAP` | waits without the s16 wrap | 540 |
| `DELTA6_MUTANT_ROOT_FLOOR` | vector root with floor division | 2 |
| `DELTA6_MUTANT_NOGEN` | handles that ignore generations | 4 |
| `DELTA6_MUTANT_SMEAR` | interpolation across a teleport | 8 |
| `DELTA6_MUTANT_FRAME_INPUT` | input latched per presentation frame | 8 |
| `DELTA6_MUTANT_LE` | hash words read little-endian | 26 |

The vector-root mutant changes only 2 lines because the division error is
negative in few steps. It is caught, but the fixture is weak there.

## 2. Target addresses and native memory

### Scenario

A 512-byte big-endian image at `0x80100000` holds six 24-byte records out of
address order. Each record has a next link, a partner reference, a handler
word, an argument word that holds an address for odd kinds and an integer
otherwise, and a value. The scenario includes one partner outside the segment,
one aligned partner inside a record but not at its start, one misaligned
argument, one unmapped handler, a signed overflow, and the release and reuse
of a record's storage while another record still names it.

The test contract: a reference must name the start of a live object inside
the segment, 4-byte aligned. Anything else is counted and never dereferenced.
Stored words survive a round trip unchanged, including words that do not
resolve.

### Representations

| | R1 guest image | R2 native objects | R3 host pointers in words |
|---|---|---|---|
| Reference | `TargetAddr` (32-bit struct) through a resolver and an object directory | generation-checked `Handle`, raw word kept | `(uint32_t)(uintptr_t)p` |
| Function reference | `FuncAddr` looked up in a table | enum index, raw word kept | host function pointer |
| Layout | the target bytes | host structs, codec at the boundary | host struct |
| Traversal and values | agree with the oracle | agree with the oracle | not comparable |
| Outside, misaligned, not-object, unmapped | 1, 1, 1, 1 reported | 1, 1, 1, 1 reported | not checked |
| Reuse of the same storage | read silently (alias) | reported as stale | not checked |
| Untouched round trip | identical by construction | identical | — |
| Pointer word survives | — | — | 0/6 x86-64 PIE, 6/6 `-no-pie`, 6/6 i386 |
| Record size | 24 | host-defined, not serialized | 32 at x86-64, 16 at i386; 48 widened |

A permissive R1 without the object directory reads the not-object partner as
raw bytes (1 raw read) and still misses the reuse.

R1 and R2 give different values after the reuse (−543 against −43), because
R2 substitutes 0 for the stale partner. That substitution is a test choice.
The original hardware has no such check. It reads whatever now occupies the
address, as R1 does. The consequence for a host layer is the same as Delta IV
reached for zero-base access: report the event, keep the target outcome, and
define nothing new until evidence says what the game does.

### Type safety

[addr_misuse.c](../../../experiments/delta6/addr_misuse.c) holds five misuses: a
host pointer cast to a guest address, address arithmetic without the
resolver, an address used as a handle, an address read as an integer, and an
equality test without a rule. With struct types, GCC and Clang reject all 5.
With `typedef uint32_t`, both accept all 5 silently. A typedef documents the
intent but does not enforce it.

### Recommendation

* **Use:** distinct fixed-width struct types for guest addresses, code
  addresses and handles. Convert only at a named boundary: a resolver for
  guest memory, a codec for serialized layouts. Keep the raw word of every
  reference that does not resolve, so a round trip is exact. Read
  big-endian data by byte assembly, never through a cast.
* **For verification:** keep target semantics (R1) as the reference
  behavior. Add generation records as a shadow that reports reuse, without
  changing the value read.
* **For native-owned objects:** handles with generations, as in R2, once the
  owning contract is established and the object no longer has to share
  storage with target data.
* **Reject:** host pointers in 32-bit words (they fail only in some builds),
  widening words to `uintptr_t` (breaks every serialized layout), plain
  typedef aliases, raw address arithmetic without an object directory, and
  disabling or weakening layout assertions.

Tradeoff: R1 keeps every target behavior, including aliasing, and costs an
accessor per field. R2 gives natural host code and real lifetime checks, but
needs a complete field map and an encoder for every record it touches, and
it can change outcomes where the target aliases. Neither is ready for
production source. Both are now testable patterns.

## 3. Verified host-side component contracts

"Verified" here means compiled, executed and equal to an independent oracle
in every listed configuration. It does not mean equal to the N64 at run time,
except where the source campaign already established that.

| Contract | Established by | Host implementation | Cases |
|---|---|---|---|
| MIPS `addu`, `subu`, `sllv`, `srlv`, `srav`, `mult(u)`, `div(u)`, `slt(u)`, `lh`/`lb` lanes | MIPS ISA, as used by Delta IV | components.c | 369 operand pairs, including INT_MIN / −1 (no trap, LO wraps) and zero divisors (reported, not computed) |
| Shared random generator, all six routines | Sigma: 7,200 results on both machines equal `RandomModel` | components.c and the **unmodified production units** | 16 seeds, 40 calls each |
| Dispatcher waits, restricted modes, s16 wrap | Prism I: 144 executions equal one model | components.c | 6 extra patterns × 5 modes × 30 dispatches × 8 controllers |
| Phase rounding, rate timer, latency table | Prism I | components.c | 15 tick counts, 9 periods × 6 call counts, 12 × 4 latencies |
| Vector length estimate | Omega, `vector_root.c` | components.c and the **unmodified production unit** | 400 inputs |
| Big-endian field access and a record codec | Delta IV byte-assembly rule | components.c | 31 offsets, 6 records, 3 overruns, odd-offset writes |
| Handle lifetimes and allocation order | synthetic | components.c | 60 operations, LIFO and lowest-free policies |

Observations:

* **Allocation order is observable.** The LIFO and lowest-free policies hand
  out different handles for the same script. A host pool must follow the
  target's documented order. It cannot pick one for convenience.
* **The vector root is an estimate, and that is the contract.** Sixteen
  truncating steps from 1 return `isqrt + 1` for nearly all inputs up to 2^24,
  overshoot by more for larger inputs, and give 52,164 for 2^31 − 1 (the true
  root is about 46,341). A native build must keep this routine, not replace it
  with `sqrt`.
* **The narrow first subtraction cannot be observed for valid inputs.** For
  squares from 1 to 2^31 − 1, `(int)(1u - square)` equals `1 - square`. It
  matters for matching, not for behavior.
* **Cross-unit declarations disagree.** `engine_math.c` declares
  `random_uniform(int)` and `segment_wp_80015f80.c` defines
  `random_uniform(unsigned int)`. That is harmless here, but link-time
  optimization or a stricter linker would flag it. Such mismatches belong on
  the list before any host build links whole subsystems.

The production probe compiles each unit with `-Wall -Wextra` and only `-Isrc`.
The only warning is an unused parameter in `func_800707B4`.

## 4. Timing and independent presentation

The fixture builds on [Prism I §5](../prism/prism1.md#5-implications-for-high-framerate-rendering):
simulation stays at the original dispatch cadence, and presentation only
interpolates.

* **Simulation:** 30 dispatches per second, Prism I's steady policy
  (extra = 2). A mover reflects at two walls. A waiter follows the
  dispatcher rule: one controller toggles a discrete pose and one teleports
  the object half a screen. A frame counter follows the rate timer.
* **Time:** integer nanoseconds. The accumulator holds nanoseconds × 30, so
  one dispatch is exactly 10^9 units. At most 8 dispatches run per frame.
  Time beyond that is dropped and counted.
* **Input:** four events with simulation timestamps, latched on the
  dispatch whose interval contains them.
* **Presentation:** reads two completed states and an alpha. It
  interpolates positions, snaps after a teleport and draws the pose and frame
  from the current state only.

| Schedule | Frames | Ticks run | Ticks at 10 s | Dropped | 300-tick trace | Frame-latched trace |
|---|---:|---:|---:|---:|---|---|
| 30 Hz | 301 | 300 | 300 | 0 | `608a1b27` | `7f5b8b43` |
| 60, 75, 120, 144, 240 Hz | 601 to 2,401 | 300 | 300 | 0 | `608a1b27` | `72af2ff2` |
| 1,000 Hz | 10,001 | 300 | 300 | 0 | `608a1b27` | `157d2805` |
| Jittered 1–50 ms, one 500 ms stall | 372 | 300 | 292 | 7 | `608a1b27` | `ad2e849e` |

Every interpolated position stayed between its two states, and no frame drew
the teleported object between its old and new place. The mutant that
interpolates across the teleport fails at every rate.

Findings:

* **Presentation frequency did not change the simulation** in any schedule,
  including the stall. The clamp delayed the simulation against wall time by
  7 ticks, but the ticks were the same ticks. Whether to drop or catch up is
  a policy decision, and it changes wall-clock timing only.
* **Input must carry simulation time.** Polling input per frame made the
  outcome depend on the presentation rate (4 traces for 8 schedules).
* **Do not accumulate time in floating point.** Over 10 s:

| Rate | IEEE double | IEEE single | x87 (gcc, i386) | clang, i386 |
|---|---:|---:|---:|---:|
| 30 Hz | 300 | 300 | 299 / 300 | 300 / 300 |
| 75 Hz | 300 | 299 | 300 / 299 | 300 / 299 |
| 144 Hz | **299** | **299** | 299 / 300 | 300 / 299 |
| 1,000 Hz | 300 | 299 | 300 / 299 | 300 / 299 |

  (Double / single where two numbers are given.) The SSE2 builds equal the
  IEEE columns. The tick count depends on the rate, the precision and the
  compiler.

Identical traces show determinism, not responsiveness. The fixture does not
measure how soon an abrupt input becomes visible, or when the first full new
state is drawn, against a baseline that always draws the latest state. That
needs an abrupt-action trace and belongs to the next presentation experiment.

Not covered: real display timing, vsync, device input, audio clocks and any
original presentation. Prism I's live cadence and gameplay equivalence remain
unverified, and nothing here assumes them.

## 5. Randomizer architecture

### What MKMSZR already separates

Read at `6c86468` of [MKMSZ-Randomizer](https://github.com/smeagol44/MKMSZ-Randomizer):

* `global_generation.py` is pure logic: a catalog of 85 (or 92) locations
  with requirement sets, a domain-separated SHA-256 Fisher-Yates candidate per
  attempt, a fixed-point reachability solver, an explicit caller-owned
  `CompletionPolicy` and a retry ceiling. Physical placement is
  deliberately left to `resource_materialization.py` and the patches.
* `enemy_planner.py` uses the same digest pattern in its own domain.
* Seeds are 64-bit values written as hexadecimal strings, encoded as UTF-8.

### Where it is still tied to the N64

* `data/pickups.py` keeps the location requirements next to the N64 record
  identity bytes (`+0x10..+0x2B`), and `global_items.py` derives logical
  items from those bytes and from N64 callback addresses (`0x800388FC` and
  others). The item catalog is therefore keyed partly by target addresses.
* Persistence, inventory boxes, the 16 KiB native memory block and stage
  resource slots exist only as ROM patches.

### Synthetic demonstration

[seedplace.c](../../../experiments/delta6/seedplace.c) follows the same shape with
16 synthetic locations, 16 items, three keys, a two-upgrade requirement and
an optional side area. The output is a canonical big-endian table
(location, item, sphere) and its digest. For 7 seeds, including the empty
seed, spaces and non-ASCII UTF-8, and two policies (all locations, beatable),
all 14 placements and digests are identical in 11 configurations and equal
the Python oracle. One seed accepts a different attempt under each policy, so
the policy is not decorative.

The `compat` section runs only the candidate step with MKMSZR's domain
(`MKMSZR:PICKUPS:GLOBAL:V2` and its NUL) and size 85. For 4 seeds and attempts
0, 1 and 2^32 − 1, the C output equals the oracle in every configuration, and
the oracle equals `candidate_permutation` from the MKMSZR checkout in 12 of 12
cases. A native or C integration can reproduce today's seeds exactly.

### Recommendations

1. **Split the catalog.** Keep abstract location IDs, item IDs and
   requirements in a platform-independent module. Move record identity bytes
   and callback addresses into an N64 mapping table, keyed by item ID. Prism I
   shows that the PS1 ordinary pickups pair one-to-one, so a PS1 column is
   feasible. A native column needs the engine contracts below.
2. **Freeze the generator as a versioned specification**: domain bytes, UTF-8
   seed, the NUL, big-endian attempt and counter, the first 8 digest bytes
   big-endian, modulo `i + 1`. The modulo bias is below 2^−57 and is part of the
   specification.
3. **Make a canonical placement table the boundary.** The patcher consumes it
   today and another platform could consume the same bytes. A digest of the
   table, settings and generator version identifies a seed everywhere.
4. **Test seeds by golden digests** per seed, settings and generator version,
   in CI and across languages. `tools/delta6.py --randomizer` is a working
   example for the candidate step.
5. **Keep the randomizer's own generator.** Prism I found that the in-game
   generator is seeded from hardware counters, so placement must never
   depend on it.
6. **Describe runtime integration as interfaces**, not patches:
   `collected(location)`, `grant(item)`, inventory capacity and insert rules,
   and progression gates.

This campaign did not change the randomizer, migrate any of it or recreate
any level.

### Engine contracts needed for integration

* Pickup records: which fields belong to the destination (position,
  collected flag) and which move with the item (behavior, callback, extents,
  resource selector, presentation).
* Award semantics per item class: inventory insert, native effect, power
  upgrade.
* Persistence of collected flags across stage reloads, deaths and title
  transitions.
* Inventory capacity and full-inventory behavior.
* Progression gates: the Fortress XP gate, required powers, stage completion.
* The scripted Temple check.
* Enemy substitution: resource ownership and pool capacity per stage (Omega
  XI and XIII lifetime work).

## 6. Outstanding engine and platform dependencies

Carried from [Delta IV](delta4.md#outstanding-semantic-dependencies), with
what this campaign changed:

| Dependency | Status after Delta VI |
|---|---|
| Allocator return contracts (204 sites) | Open. The address model can represent all three answers (address, offset, handle), but which one applies is semantic. |
| `Controller.args` and `arg0` word typing | Open. The fixture shows the integer-or-address word can be resolved safely, but only per known kind. |
| Callback registration (97 sites) | Pattern verified: a `FuncAddr` table preserves the word and reports unmapped entries. The consumers are still open. |
| Untyped `Controller`/`Actor` members | Open. Blocks any decoded record for the two largest types. |
| Stream formats (457 alignment sites) | Open. Byte-assembly decoders are verified, but no format is documented enough to use them. |
| Zero-base and stale access | Pattern clarified: report, keep the target outcome (§2). |
| Overlay-relative addresses | Open. Not exercised. |
| Bit-field records in `sequence.h` | Open. |
| Gated layout assertions | Policy decision still pending (Delta IV roadmap step 2). |
| Floating-point equivalence with the N64 | Open. Host determinism needs SSE2 and no contraction. Equality with the target was not measured. |
| Cross-unit declaration agreement | New. One mismatch found in the probed units. A whole-subsystem host link needs a check. |
| Register bindings and inline asm | Unchanged. A host build must compile without them, which needs a build-side decision. |
| Platform: Windows, MSVC, clang-cl, macOS, big-endian hosts | Not run. |

## 7. Updated portability diagnostics

[delta6.py](../../../tools/delta6.py) separates the levels that earlier reports could
not:

| Level | Meaning |
|---|---|
| Syntax | the compiler accepts every translation unit |
| Object | every unit compiles to an object |
| Link | the executable links |
| Execute | it runs and exits with status 0 |
| Behavior | every compared line equals the independent oracle |
| Synthetic coverage | which contracts the fixtures exercise, and the mutants that prove sensitivity |
| Outstanding dependencies | §6 |

An unavailable configuration is recorded as unavailable, never as a pass or
a failure. Lines whose values depend on host placement or evaluation mode are
recorded as hazards and are not compared.

For production source, `build/delta6.json` combines the Delta IV receipts with
the probe into one ladder:

| Production units (1,288) | `-m32` | `-m64` |
|---|---:|---:|
| Syntax accepted | 1,270 | 309 |
| Object accepted | 1,175 | 306 |
| Executed on a host | 5 | 5 |
| Behavior verified | 5 (7 functions) | 5 (7 functions) |

These are counts of units at each level, not progress toward a port. Only the
first two rows are measured over all units. The last two cover the probed
units only.

Other changes:

* `make delta6-experiments`, included in `make host-diagnostics` after the
  audit. `RANDOMIZER=<checkout>` adds the MKMSZR comparison.
* [tests/host/test_delta6.py](../../../tests/host/test_delta6.py): 19 tests covering the
  oracles, the established-model loader, mutants, misuse classification and
  three command-line paths: a host with no runnable configuration, a misuse
  control that fails, and a host without Clang. A compiler that is missing
  or cannot be launched is recorded as unavailable and never raises. The
  runner tests skip without GCC.
* Exit statuses: 0 when every check ran and passed, 1 when a check failed or
  a control was not established, 2 when no configuration could build. With
  status 2 the report is still written, every level is marked unavailable and
  the mutants and misuse checks are recorded as not run.
* A misuse case counts as rejected only when its plain-typedef control
  compiles and the struct build stops with a compiler diagnostic. A failing
  control, a timeout or a compiler failure is recorded as `invalid-control`
  or `inconclusive` and fails the run.
* Tracker: one behavioral evidence row ("Host contracts · Native (Linux)") in
  the [receipts](../../../tracker/records/evidence.json) and two sentences in the
  native PC panel. The portability ledger gets no row, because `097d355`
  measures the same as Omega XIII and the ledger needs the pinned `cc1`.

## 8. Next native engineering milestone

**Supported by evidence:** fixed-width struct address types with checked
conversion; byte-assembled big-endian access with explicit codecs; integer
time with simulation-timestamped input; presentation-only interpolation with
discontinuity flags; a hash-based seeded generator with canonical output;
production units with established contracts tested on a host, unmodified.

**Reject or defer:** host pointers in guest words; widening guest words;
plain typedef address aliases; floating-point time accumulation; frame-rate
input polling; a production-wide abstraction layer, mass pointer migration,
renderer, audio backend or alternative build.

**Interfaces that justify standardization**, inside experiments and tests
only for now: the address, code-address and handle types with a resolver and
a codec; the big-endian access helpers; the integer time base and input
queue; the placement table format. None should enter `src/` before a contract
needs it.

**Ready for a larger pilot?** Ready for a production-unit host-test pilot,
not for a native engine pilot. The pilot would:

1. Extend the probe to more units in the no-diagnostic tier (249 units, 369
   exact functions) that have established contracts, one subsystem at a time.
   Audio and the math helpers are the obvious candidates. Each unit needs an
   independent oracle. Compiling cleanly is not enough.
2. Add the first layout-only unit with a decoded record, using the R1
   pattern. That forces the gated-assertion policy and one `Controller`
   field map, and it shows whether the codec approach scales.
3. Settle the allocator and argument-word contracts with Sigma before any
   unit that depends on them.
4. Add Windows (MSVC and clang-cl) and a big-endian emulated host to the
   configuration matrix, and pin floating-point flags.
5. For presentation, measure responsiveness on the same fixture: the first
   visible response and the first full new state after an abrupt input,
   against a draw-latest-state baseline.

Exit criteria for the pilot: every probed unit unmodified, every
configuration recorded, independent oracles, mutants caught, and the
three ROM builds unchanged.

## Verification

| Check | `main` 097d355 | This branch |
|---|---|---|
| Host probe and object audit | 18 / 979 rejected, 113 / 982 objects | identical |
| Delta IV fixtures | pass | pass |
| `tools/delta6.py` | — | 11 of 11 configurations available. 4 synthetic fixtures and the production probe pass in all 11. float_probe differs in 3 configurations as described. 8 of 8 mutants caught, 10 of 10 misuse cases rejected with a working plain-typedef control, MKMSZR 12 of 12 |
| `tests.test_delta6` | — | 19 passed, also with Clang removed from `PATH` |
| `tests.test_portability_audit`, `test_tracker*` | — | 8 passed and 1 skipped (needs `make setup`); 18 tracker tests passed |
| `make test` (media-free) | not rerun | 116 run: 80 passed, 1 skipped, 35 failed to import `elftools`, `rabbitizer`, `rapidfuzz` or `unicorn`, which are not installed here. No failure is in code this branch touches |
| Tracker | — | `progress_dashboard.py --check` and `tracker_data.py --check` pass |

Not performed:

* `make n64-check` and the three ROM comparisons. No source or build input
  changed. The pinned toolchain is not installed in this environment.
* The layout probe against the pinned GCC 2.7.2 `cc1`.
* The tracker browser smoke test.
* A hosted 32-bit glibc build (no 32-bit C library). The freestanding i386
  profile is used instead.
* Clang AddressSanitizer (no compiler-rt). Clang UBSan ran in trap mode.
* Windows, MSVC, clang-cl, macOS, AArch64 and any big-endian host.
* Any comparison with the N64 at run time. Equivalence comes only from the
  campaigns that established each contract.

## Limitations

* The fixtures are small by design. Passing them shows that a pattern
  works, not that game code written against it would.
* The production probe covers seven leaf functions with no pointer-bearing
  records. It does not show that any larger unit can run on a host.
* The oracles for synthetic contracts were written for this campaign. The
  random generator and dispatcher oracles run the earlier campaigns' models.
  Both kinds are independent of the C under test, but not of the stated
  contract.
* The address scenario's stale-reference rule is a test contract. The
  target's behavior after reuse is aliasing, and the game's dependence on it
  is unknown.
* Timing uses synthetic objects and one simulation rate.

## Provenance

Measured on 21 December 2026 on Linux 6.18 x86-64 with GCC 13.3.0, Clang
18.1.3 and Python 3.13. The MKMSZR comparison read `6c86468`. No ROM, image,
asset, compiler output or randomizer code is committed.
