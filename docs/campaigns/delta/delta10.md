# Operation Delta X · Platform foundations

Delta VIII and IX measured what stands between the recovered C and a native
build. This campaign builds the shared pieces that remove those blockers and
runs them. It adds host tools, an isolated compatibility layer, checks that
execute on several host ABIs and a readiness ledger. No file under `src/`,
`config/`, `native/` or `ps1/` changes, and no manifest row, function, byte,
layout or build input changes. The base is merged `main` at `7ccbfe4` (Delta IX,
[#172](https://github.com/smeagol44/MKMSZ-Decomp/pull/172)), which includes
Prism III ([#173](https://github.com/smeagol44/MKMSZ-Decomp/pull/173)) and
Aurora II ([#171](https://github.com/smeagol44/MKMSZ-Decomp/pull/171)). On that
tree `make dependency-core` reproduces every Delta IX count. Aurora III
([#174](https://github.com/smeagol44/MKMSZ-Decomp/pull/174)) merged afterwards at
`605cef7`. It changes no file under `src/`, `config/`, `asm/` or `tools/`, so
every measurement here holds for it unchanged. Omega XV
([#176](https://github.com/smeagol44/MKMSZ-Decomp/pull/176)) merged at `7059f65`
during review and changes the manifest, 32 units and the dependency graph.
Sections 1 to 6 report the Delta IX tree, kept as the historical row; the
same measurement of the Omega XV tree is a separate row (§7.1). Each count below
is a number of host ABIs, units, functions, calls or records. None is a
percentage of a port, and the levels must not be added together.

## Result

1. **Six of the eleven measured host ABIs build the whole tree with the
   target's record sizes and member offsets; five also match its alignment.**
   Clang's layouts of all 166 records agree with big-endian o32 in size,
   member offset and alignment on Linux x86 with `-malign-double`, x32,
   32-bit ARM, WebAssembly and Windows x86 through MinGW. Plain Linux x86
   has the same sizes and offsets but aligns two records differently. All
   1,240 units compile on each of the six with every layout assertion in
   force, and the whole tree's placeholder link succeeds for Linux x86, x32,
   ARM, Windows x86 and WebAssembly. A placeholder link shows that references
   resolve; it is not executable game compatibility. Every 64-bit ABI moves the same 69
   records, and 944 units are rejected there by their own assertions (§1).
2. **Two alignment and bit-field details decide the 32-bit picture.** The
   i386 System V ABI aligns `long long` to 4, so `Controller` and `Corner`
   differ in alignment only. `-malign-double` (Microsoft's default for x86)
   removes the difference. Microsoft's record layout moves three bit-field
   records, `SequenceSlot`, `SequenceTrack` and `SequenceVoice`, and no
   assertion covers them, so an MSVC build would compile with silently
   different records. MinGW with `-mno-ms-bitfields` matches o32 (§1.2).
3. **The target's 64-bit division is not exact division, and C's operator is
   not a safe replacement.** The ROM's two helpers, run in a small MIPS
   interpreter, agree with the stated contract on all 13,187 inputs. Zero
   divisors trap with `break 7`. `INT64_MIN / -1` returns `INT64_MIN`, where C
   is undefined and x86 raises SIGFPE. For divisors of 2^32 or more, a dividend
   of exactly divisor × 2^j returns 2^j − 1 (1,436 of the inputs). A host
   implementation that follows the routine step by step is checked on five
   ABIs (§2).
4. **A compatibility layer implements 41 platform keys and runs everywhere it
   was tested.** Caches, interrupts, Count and time, `sprintf`, message
   queues, events, timers, the VI retrace, VI, AI, SP, PI DMA, controllers,
   the address model and the division helpers. It passes its oracles on
   x86-64, i386 (GCC and Clang, with and without `-malign-double`) and
   WebAssembly under Node.js. The same five ABIs run Delta VI's production
   probe with the layer's division helper and agree on all 465 oracle lines (§3).
5. **With real services, 1,066 exact functions link-closed, against 835 with
   none.** The whole tree links against the layer on Linux x86 with
   `-malign-double`, the ledger's reference link, with 40
   labels bound to its routines and 27 platform placeholders left. The
   portability ceiling stays 1,327. Of the remaining services, the context
   switch is worth 220 more functions, Controller Pak storage 23, and threads
   and managers none by themselves (§4). On the Omega XV tree the layer still
   closes 1,066 of 2,276, the ceiling rises to 2,255 and the context switch is
   worth 380 (§7.1).
6. **Host profile v3 fixes declarations without changing what callers pass.**
   It rewrites 128 declarations in 98 files of a temporary copy, and all
   1,240 units still compile at both widths. Narrow returns (5) and ignored
   returns (19) are gone, K&R declarations fall from 10 to 1. Hazards fall from
   60 to 54 at -m32 and 76 to 70 at -m64, LTO mismatches from 118 to 110.
   WebAssembly, which types every call, found 26 C-to-C calls that would
   trap. 13 remain, and every one is an argument-count or return-class
   disagreement with the definition, which is matching review's to decide (§5).
7. **Target records are readable at any host width.** A generator turns
   Clang's o32 layout into accessors for all 146 shared records (1,149
   members, 172 pointers as 32-bit target addresses). On 32-bit ABIs every
   offset is checked against the host compiler at compile time, and 1,084
   accessor reads equal the native struct read. On x86-64, i386 and
   WebAssembly the accessors read and write every scalar member in both byte
   orders with the digest Python predicts. A changed offset is rejected (§6).
8. **The tracker carries a platform-foundations series**, written only by
   `tools/platform_foundations.py --at` (§7). Ranked blockers and
   recommendations follow (§8, §9).

## Reproduce

From the repository root with Python 3.11+, GCC with `-m32` and `-mx32`,
Clang 18, LLD (`ld.lld`, `lld-link`, `wasm-ld`) and Node.js. No ROM, pinned
toolchain or private media:

```sh
make platform-foundations                       # everything below, about eight minutes
python3 tools/host_abi.py                       # §1, build/host-abi.json
python3 tools/target_arith.py                   # §2, the contract and its digests
python3 tools/target_arith.py --rom baserom.z64 # §2, the ROM routines against it, your own image
python3 tools/platform_foundations.py           # §3, the layer and the production probe on every ABI
python3 tools/host_declarations.py              # §5, build/host-declarations.json
python3 tools/target_records.py                 # §6, build/delta10/target_records.h
python3 tools/platform_foundations.py --all --row   # the ledger row of this tree
PYTHONPATH=tools python3 -m unittest tests.host.test_platform_foundations -v
```

`--row` and `--at` write a row only from a complete measurement (§7). They
refuse otherwise.

## Baseline

| Measurement on `7ccbfe4` | Value | Method |
|---|---|---|
| Exact functions / bytes | 2,255 / 723,444 | `config/functions.tsv`, unchanged since Sigma III |
| Translation units | 1,240 | `src/**/*.c` |
| Delta IX method | 835 functions link-closed under profile v2, ceiling 1,327, hazards 60 / 76, layout 870 / 866 units | `make dependency-core`, reproduced exactly |

## 1. Host ABIs

### 1.1 The matrix

[host_abi.py](../../../tools/host_abi.py) measures every record of the layout
probe with Clang for each ABI and compares size, alignment and every member
offset with Clang's o32 layout. Clang's i386 and x86-64 layouts equal GCC's
for every record (control). It then compiles a temporary copy of `src/` under
host profile v2 with **every layout assertion left in force**, so an ABI whose
records differ is rejected exactly where the target rules say it must be, and
links the result with classified placeholders.

| ABI | Records equal to o32 | Moved | Alignment only | Compile, assertions in force | Full-tree link |
|---|---:|---:|---:|---:|---|
| Linux x86 (`-m32`) | 164 | 0 | 2 | 1,240 | ld.lld |
| Linux x86 (`-m32 -malign-double`) | 166 | 0 | 0 | 1,240 | ld.lld |
| Linux x32 (`-mx32`) | 166 | 0 | 0 | 1,240 | ld.lld |
| Linux ARM 32-bit (`armv7-linux-gnueabihf`) | 166 | 0 | 0 | 1,240 | ld.lld |
| Windows x86, MinGW (`-mno-ms-bitfields`) | 166 | 0 | 0 | 1,240 | lld-link |
| Windows x86, Microsoft layout | 163 | 3 | 0 | 1,240 | lld-link |
| WebAssembly (`wasm32`) | 166 | 0 | 0 | 1,240 | wasm-ld |
| Linux x86-64 | 97 | 69 | 0 | 296 | — |
| Windows x86-64 | 97 | 69 | 0 | 296 | — |
| Linux ARM 64-bit | 97 | 69 | 0 | 296 | — |
| macOS (arm64) | 97 | 69 | 0 | 296 | — |

At 64 bits all 944 rejections are layout
assertions: `check_actor` and `check_controller` alone reject 884 units, and 37
of the asserted sizes differ. The placeholder links bind 65 platform symbols,
32 game functions, 2 runtime helpers and 1,651 data symbols at every measured
32-bit ABI that links, plus each host's own runtime (`__aeabi_*` on ARM, `_aulldiv` and
`_fltused` on Microsoft's ABI).

### 1.2 What the 32-bit rows mean

* **Alignment.** The i386 System V ABI aligns `long long` and `double` to 4
  inside records; o32 aligns them to 8. Every offset of `Controller` and
  `Corner` still agrees, which is why Delta VIII and IX found no member-level
  hazard at -m32. `-malign-double` gives full identity on Linux; Microsoft's
  x86 compilers align 8-byte members to 8 by default.
* **Bit-fields.** Microsoft's layout allocates bit-fields per declared type,
  which moves the three sequence records. Their sizes are not asserted, so a
  Microsoft-layout build compiles. MinGW with GCC's allocation
  (`-mno-ms-bitfields`) matches o32. Bit-field order inside a word still
  differs between big- and little-endian hosts on every ABI; only target
  memory images need it (§6).
* **WebAssembly.** wasm32 is ILP32 with 8-byte alignment of 64-bit members.
  Clang 18's WebAssembly back end crashes on common symbols, so this ABI uses
  `-fno-common`; the whole tree still links, with no duplicate definition.
  wasm-ld types every symbol and every call (§5).
* **x32.** The tree compiles and links. This host's kernel does not run x32
  binaries, so no x32 result is executed here.

## 2. The division helpers

[target_arith.py](../../../tools/target_arith.py) states the contract of
`func_800980A0` (signed) and `func_80098210` (unsigned), the two runtime
helpers that `vector_root.c`, `io_8008B430.c` and `display_setup.c` call. With
`--rom` it executes the original routines from the user's ROM in a MIPS
interpreter that decodes only the integer instructions they use and fails
closed on anything else. No ROM byte or instruction is written anywhere.

| Check on 13,187 inputs | Signed | Unsigned |
|---|---:|---:|
| ROM routine agrees with the contract | 13,187 | 13,187 |
| Zero divisor, `break 7` | 180 | 180 |
| Quotient differs from exact division | 1,436 (inherited) | 1,436 |

The inputs are every pair of 20 edge values, 4,000 pseudo-random pairs of
mixed widths, the call sites' divisors (2, 1,000,000 and 16,666,000,000),
exact power-of-two multiples on both sides of 2^32 with their neighbours, and
3,000 divisors below 2^32.

The routines are hand-written assembly, not libgcc. Divisors below 2^32 go to
a `divu`-based routine (80097FD4) that is exact. Larger divisors go to a
shift-and-subtract routine (80097ED8). Its alignment loop stops one step
short when the doubled divisor equals the dividend, so `0x8000000000000000 /
0x100000000` returns `0x7FFFFFFF`. The game's three call sites divide by 2,
1,000,000 and `2 * estimate`, all below 2^32 in the cases examined, so the
inexact path is a fidelity detail for a host, not a defect seen in play.

[runtime64.c](../../../experiments/delta10/compat/runtime64.c) follows both
routines step by step with 32-bit operations. On every ABI of §3 its digests
over the same inputs equal the contract's, the zero divisor calls a trap hook
(`__builtin_trap` by default) and `INT64_MIN / -1` returns `INT64_MIN`.

## 3. The compatibility layer

[compat/](../../../experiments/delta10/compat/compat.h) is a deterministic,
single-threaded host layer with libultra's names and argument lists.
[services.tsv](../../../experiments/delta10/compat/services.tsv) binds each
platform key to its routine and states the model. The formatter is named
`compat_sprintf`: under `_FORTIFY_SOURCE` a hosted build otherwise binds the C
library's `sprintf` and its floating point, and the target's routine has none.

| Service | Model |
|---|---|
| Caches (4 keys) | no-ops: host caches are coherent and code is not loaded by DMA |
| Interrupts (6 keys, two in the audio library) | an enable flag and a mask, saved and restored as libultra does |
| Count, time (2) | a virtual Count at 46,875,000 Hz, advanced only by the host |
| `sprintf` | libultra's integer, character and string conversions; anything else writes `?` and counts an error |
| Message queues (4) | libultra semantics; a blocking receive on an empty queue calls the host's hook, then reports would-block |
| Events, timers, VI retrace (3) | fired by the host's clock, NTSC fields every 781,250 counts. An advance delivers every event due up to and including its end; events due at one count are all delivered at that instant, timers in the order they were set and then the field, so a split advance delivers exactly what one combined advance does |
| VI, AI, SP (12) | recorded for the presentation and audio layers; `osAiSetFrequency` follows libultra's single-precision DAC rate |
| Controllers (4) | pad states injected by the host; queries complete at once |
| PI DMA, address model (2) | reads from a registered cartridge image, out of range fails closed; unmapped addresses return `FFFFFFFF` |
| Division helpers (2) | §2 |

[check_compat.c](../../../experiments/delta10/check_compat.c) checks the layer
against oracles stated in [platform_foundations.py](../../../tools/platform_foundations.py):
the division digests, queue order and results, timer and retrace order over
3,200,000 counts, events that fall on one count (two one-shot timers and a
periodic timer due on a field, with a retrace message every field) against an
independent event list in Python, the same receipts after an advance split
three ways, controller, DMA, address and interrupt results, and ten `sprintf`
cases against the host C library. The coincident-event lines fail on the
first version of this layer, which lost the field and deferred one timer.

A run counts as the whole-matrix certification only when the C library
reference ran and every configuration but x32 built and ran both the layer
and the production probe, with the output compared across all of them; x32
must build. A run of fewer configurations still reports agreement, labelled
partial.

| ABI | Layer: oracle lines | `sprintf` vs C library | Fail-closed format | Production probe |
|---|---:|---:|---|---:|
| GCC x86-64, hosted | 33 / 33 | 10 / 10 | yes | 465 / 465 |
| GCC i386 | 33 / 33 | 10 / 10 | yes | 465 / 465 |
| GCC i386 `-malign-double` | 33 / 33 | 10 / 10 | yes | 465 / 465 |
| Clang i386 | 33 / 33 | 10 / 10 | yes | 465 / 465 |
| Clang wasm32, Node.js | 33 / 33 | 10 / 10 | yes | 465 / 465 |
| GCC x32 | built, not run here | | | built, not run here |

Every ABI that ran printed the same lines, apart from the pointer width and
the size check of the boundary records (on 64 bits three of the five differ,
as expected). The production probe is Delta VI's
[production_probe.c](../../../experiments/delta6/production_probe.c), unchanged,
force-included with an output shim and its own division helper renamed, so
the unmodified `vector_root.c` calls the layer's helper instead. It checks the
random number generator and the vector root of five unmodified units against
Delta VI's oracles.

## 4. Real services in the whole tree

host_abi.py links the whole tree a second time with the layer's objects. Each
label that recovered C uses for a routine the layer implements is bound to it
(`func_8008F1A0` to `osRecvMesg`, for example), and only the rest get
placeholders. The link succeeds at Linux x86 (both alignments), x32, 32-bit
ARM and both Windows layouts, with no duplicate definition: 40 labels of 39
keys are real, 27 platform symbols remain placeholders. wasm-ld has no
`--defsym`, so WebAssembly has no labelled link against the layer yet.

[dependency_core.py](../../../tools/dependency_core.py) gains an optional
scenario for the layer's keys. Exact functions link-closed at -m64 (-m32 agrees):

| Supplied | Functions | Bytes | Units |
|---|---:|---:|---:|
| nothing (host profile v2) | 835 | 155,584 | 514 |
| **the compatibility layer** | **1,066** | **203,532** | **668** |
| the layer and Controller Pak storage | 1,089 | 209,588 | 686 |
| the layer and the context switch | 1,286 | 311,356 | 799 |
| the layer and threads and managers | 1,066 | 203,532 | 668 |
| portability ceiling (every platform routine and runtime helper) | 1,327 | 327,136 | 826 |

The function core's platform needs fall from 37 to 21: the context switch (3)
and Controller Pak storage (18). Threads, the PI and VI managers and
`osInitialize` belong to boot code that needs other routines first.

## 5. Host profile v3: declarations

GCC 2.7.2 compiled each caller against its own declaration, so the target's
behavior is the caller's conversion followed by the callee's ABI. Imposing the
definition's prototype on every caller would change values: a caller that
declares a `short` parameter truncates, and the target callee sees the
truncated value. [host_declarations.py](../../../tools/host_declarations.py)
therefore rewrites a declaration, in a temporary copy only, when the result
passes exactly what the original passed and reads the result as the target
does:

* the return type comes from the definition, or from the layer for a platform
  routine. A caller that declared `void` discards the value as before; a
  callee returning `u16` or `s8` is read in that type and then converted,
  which reproduces the o32 callee's extension that x86 leaves unspecified;
* the parameters stay the caller's own. A K&R `()` declaration takes the
  definition's list only when every parameter is already promoted, and a
  fixed list becomes the definition's variadic list when it matches the fixed
  part (the two `sprintf` declarations, for example).

A rewrite that a call site rejects is withdrawn everywhere and the copy is
rebuilt; one was (`func_802F360C`, called with arguments its K&R declaration
hid). All 1,240 units then compile at -m32 and -m64.

| Whole tree, Clang AST | Profile v2 -m32 / -m64 | Profile v3 -m32 / -m64 |
|---|---:|---:|
| ignored return | 19 / 19 | 0 / 0 |
| unprototyped | 10 / 10 | 1 / 1 |
| narrow return | 5 / 5 | 0 / 0 |
| class | 10 / 10 | 9 / 9 |
| arity | 6 / 6 | 6 / 6 |
| pointer against integer | 0 / 16 | 0 / 16 |
| data read with different element types | 38 / 38 | 38 / 38 |
| **hazards** | **60 / 76** | **54 / 70** |
| GCC LTO mismatches (-m32) | 118 | 110 |
| WebAssembly: C-defined functions whose callers trap | 26 | 13 |

The 13 left at the WebAssembly link are genuine disagreements with the
definition and stay as they are: 11 argument counts (`func_80007484` is
defined with four parameters and called with three, for example), one return
class (`func_80017F68`) and the withdrawn `func_802F360C`. The pointer-integer
cases need the address model, not a declaration. The 38 data symbols need
per-access byte order in a target image. Delta IX's member-level layout
counts are unchanged; profile v3 changes no record.

## 6. Target records at any width

[target_records.py](../../../tools/target_records.py) reads Clang's o32 record
layout of every shared record (`-fdump-record-layouts-canonical`) and writes
`build/delta10/target_records.h`: an offset constant and typed accessors per
member over a guest image ([target_image.h](../../../experiments/delta10/target_image.h)).
A target address is a 32-bit value, never a host pointer. Pointers come back
as `TargetAddr`, the byte order is a property of the image, and an
out-of-range access touches nothing and counts a fault.

| Accessors | Count |
|---|---:|
| Shared records | 146 |
| Members | 1,149 |
| Integer / pointer / floating point | 906 / 172 / 9 |
| Nested records (address accessor) | 44 |
| Bit-fields (left to the word read) | 18 |

| Check | Result |
|---|---|
| Every offset and size against the host compiler at compile time, original headers included | passes at GCC i386 (both alignments) and Clang wasm32 |
| Native struct read against the accessor, every scalar and first array element | 1,084 reads, no mismatch, same three ABIs |
| One generated offset changed | rejected at compile time |
| Every scalar member written and read through the accessors, little- and big-endian images, no original header | 1,918 members, one digest at x86-64, i386 and wasm32, equal to Python's |

The 64-bit run proves only that the accessors give width-independent values.
Using them in production code would be a source change, which is matching
review's; the projection in `native/player/project.py` is the existing
consumer that binds named fields to private host types.

## 7. Tracker and history

`tracker/records/platform-foundations.tsv` holds one row per merged tree and
method, written only by `platform_foundations.py --at`. It refuses a row unless
every part is present and succeeded: the declaration intake covers every unit,
both profiles have a complete AST, a full-object WebAssembly link and LTO over
every object, the required cross-ABI links and the link against the layer
succeed without duplicates, and execution is the whole-matrix certification
above. A missing or failed part is never counted as zero; the host tests hold
negative controls for each. Generator 1.5 reads it
as the optional `platform_foundations` field and shows a "Host platform
foundations" panel after "Native dependency core". The compatibility layer,
checks and oracles come from the checkout that records the row.

| Milestone | ABIs with o32 sizes and offsets (and alignment) | Compile, assertions in force (32 / 64) | Link-closed: none / layer / ceiling | Hazards v2 → v3 (-m64) | WebAssembly call mismatches |
|---|---:|---:|---:|---:|---:|
| Delta IX ([#172](https://github.com/smeagol44/MKMSZ-Decomp/pull/172)) | 6 (5) of 11 | 1,240 / 296 | 835 / 1,066 / 1,327 | 76 → 70 | 26 → 13 |

| Omega XV ([#176](https://github.com/smeagol44/MKMSZ-Decomp/pull/176)) | 6 (5) of 11 | 1,251 / 296 | 835 / 1,066 / 2,255 | 80 → 74 | 26 → 13 |

Prism III and Aurora II change no unit, header or manifest the measurement
reads, and this campaign changes none, so they have no row of their own. The
native readiness and dependency-core ledgers keep their rows; nothing here
changes what they measure.

### 7.1 The Omega XV tree

The Delta IX row stays as recorded. The Omega XV row was measured afterwards
with `--at "Omega XV:176:7059f655…"` in a temporary worktree of the merge
commit, with the same tools, checks and oracles, and passed the same
completeness gate.

| Measure | Delta IX `7ccbfe4` | Omega XV `7059f65` |
|---|---:|---:|
| Exact functions / units | 2,255 / 1,240 | 2,276 / 1,251 |
| Units compiling with assertions in force, 32-bit / x86-64 | 1,240 / 296 | 1,251 / 296 |
| ABIs with o32 sizes and offsets (and alignment) | 6 (5) | 6 (5) |
| Link-closed: none / layer / ceiling | 835 / 1,066 / 1,327 | 835 / 1,066 / 2,255 |
| The layer and the context switch | 1,286 (+220) | 1,446 (+380) |
| The layer and Controller Pak storage | 1,089 (+23) | 1,089 (+23) |
| Declarations rewritten by profile v3 | 128 | 130 |
| Hazards v2 → v3, -m32 / -m64 | 60 → 54 / 76 → 70 | 64 → 58 / 80 → 74 |
| LTO mismatches v2 → v3, -m32 | 118 → 110 | 123 → 115 |
| WebAssembly call mismatches v2 → v3 | 26 → 13 | 26 → 13 |
| Records, members, native reads | 146, 1,149, 1,084 | 146, 1,149, 1,084 |
| Execution: ABIs, production probe lines | 5, 465 | 5, 465 |

Omega XV recovers every game function the core still needed, so the ceiling
almost doubles. The layer's own count does not move: the newly closable
functions wait on platform services the layer leaves out. The context switch
is now worth 380 functions, and the core's remaining platform needs are the
same 21 keys, the context switch (3) and Controller Pak storage (18). The new
units add four declaration hazards at each width under v2, and v3 removes six
at each width as before.

## 8. Remaining blockers, ranked by impact

| Rank | Blocker | Gain | What removes it |
|---:|---|---|---|
| 1 | The context switch (`context_save`, `_resume`, `_restart`, `_switch`) | +380 functions on top of the layer on the Omega XV tree (+220 at Delta IX) | a host scheduler bound to these four keys. [Aurora III](../aurora/aurora3.md) already runs recovered dispatch and waits with SDL threads as suspended stacks in `native/`; binding its handoff to the context keys is the runtime owner's step |
| 2 | 64-bit records | 955 units rejected at x86-64, ARM64 and macOS on the Omega XV tree (944 at Delta IX) | ship a 32-bit layout build where the platform allows it, use the generated accessors in host code, or decide on compact handles for record pointers |
| 3 | `animation_advance` and the other six core game functions | +148, then +825 together (Delta IX) | recovered in Omega XV; the ceiling rose from 1,327 to 2,255 (§7.1) |
| 4 | 13 declaration disagreements WebAssembly rejects | needed for a WebAssembly build | matching review of 11 argument counts and one return class, in Opus's sources |
| 5 | Controller Pak storage (17 keys) | +23 functions, and saves | an `osPfs` layer over host files, after a format check against real pak images |
| 6 | Three bit-field records under Microsoft's layout | silent difference in an MSVC build | size assertions for the sequence records (matching review), or MinGW only |
| 7 | Threads, managers, `osInitialize` | none until boot code closes | the scheduler of rank 1 |

## 9. Recommendations

These are proposals for the owner's decision. None of them replaces Aurora's
current working native configuration or authorizes a change to `native/`.

1. **Make a 32-bit layout build the first native configuration.** Linux x86
   with `-malign-double`, Windows x86 through MinGW with
   `-mno-ms-bitfields`, 32-bit ARM and WebAssembly compile every unit with
   every assertion in force. Linux x86 and WebAssembly already ran the layer
   and production code here; Windows and ARM were compiled and linked only. Keep x86-64 builds to code that reads target records
   through the generated accessors.
2. **Adopt the compatibility layer's contracts in the native runtime.** The
   layer is isolated on purpose; `native/` is Astra's. Its services, binding
   table and checks are written to be taken over or replaced service by
   service. Start with the context switch, worth 380 functions on the Omega XV
   tree (220 at Delta IX): Aurora III's
   stack handoff is the natural provider.
3. **Use the target's division, not C's.** Bind `func_800980A0` and
   `func_80098210` to `runtime64.c` or an equivalent that keeps `break 7`,
   `INT64_MIN / -1` and the inexact case.
4. **Run profile v3 for every host build.** It is free of matching cost and
   removes all narrow and ignored returns. Send the 13 remaining
   disagreements to matching review with the list in §5.
5. **Add size assertions for `SequenceSlot`, `SequenceTrack` and
   `SequenceVoice`.** A reviewed change in Opus's sources; it turns a silent
   MSVC difference into a compile error.
6. **Record a platform-foundations row when a campaign changes what
   compiles, links or runs on a host**, as for the other readiness ledgers.
   This remains a proposal for the owner's decision.

## Verification

| Check | `main` 7ccbfe4 | This branch |
|---|---|---|
| `tools/dependency_core.py` (Delta IX method) | 835 / 1,321 / 1,327, hazards 60 / 76 | identical; the optional layer scenario is off by default and the ledger is unchanged |
| `tools/host_abi.py`, 11 ABIs | — | §1; layout control against GCC passes |
| `tools/target_arith.py --rom` on the user's ROM (SHA-256 `9c18254a…ffc6`) | — | 13,187 of 13,187 for both helpers |
| `tools/platform_foundations.py` | — | layer (33 oracle lines, coincident events included) and production probe pass on five ABIs; x32 built, not run (kernel); whole-matrix certification complete |
| `tools/host_declarations.py` | — | §5; 1,240 units compile under v3 at both widths |
| `tools/target_records.py` | — | §6, passes |
| `platform_foundations.py --at` | — | two ledger rows, §7: Delta IX (historical) and Omega XV `7059f65`, both through the completeness gate |
| `tests.host.test_platform_foundations` | — | 32 passed: contract, interpreter, layer, oracles, ABI helpers, profile v3 planning and rewriting, record generation, faults, ledger checks with negative controls for incomplete measurements |
| `tests.host` (all host suites) | pass | pass |
| Tracker validation and tests | pass | `tracker_data.py --check`, static build and tracker tests pass, with the new ledger validation |
| `progress_dashboard.py --check` | pass | pass, no metric change |
| `make test` | Delta IX receipt | modules this host lacks (`unicorn`, `pyelftools`, `rabbitizer`, `rapidfuzz`) fail to import, as on `main`; installing them needs the owner's approval. Every suite that imports passes. Media-free CI installs them |
| Three ROM builds (`make n64-check`) | Delta IX receipt | **not run**: the pinned toolchain is not installed here and installing it needs the owner's approval. No source, manifest, layout or build input changed |

## Limitations

* Link closure is static. Placeholders and the layer prove that references
  resolve, not that the game runs. Only the layer's checks and the five
  production units were executed.
* The layer is single-threaded. A blocking receive cannot wait; the host
  scheduler must run other work through the hook. Timer and retrace order is
  the layer's model, not measured hardware timing.
* `osAiSetFrequency` follows libultra's published formula; the ROM routine
  uses the FPU, which the interpreter does not decode.
* The interpreter executes the division routines only. It is a check of these
  routines, not an emulator.
* Profile v3 reads spelled types from Clang's AST. A declaration inside a
  macro, or a statement it cannot rebuild, is left alone and reported.
* Record accessors cover named members of shared headers. Unit-local records,
  bit-field positions and nested anonymous members are left to word reads.
* GCC 13.3, Clang 18.1, LLD 18 and Node.js 22 on Linux x86-64 only. No
  Windows, ARM or x32 binary was executed.

Tracker: new platform-foundations ledger with two rows (the Delta IX tree, kept
as historical evidence, and the Omega XV tree),
generator 1.5 and a "Host platform foundations" panel. No matching,
portability, native readiness or dependency-core row changes.

## Provenance

Measured on 22 December 2026 with GCC 13.3.0, Clang 18.1.3, LLD 18 and
Node.js 22 (Ubuntu 24.04, x86-64), Python 3.13. The ROM check ran on the
owner's clean image locally and read-only. No ROM, image, asset, instruction
listing or compiler output is committed.
