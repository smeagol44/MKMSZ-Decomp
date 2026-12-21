# Task 13 — shared engine contracts (bounded evidence milestone)

Baseline: merged main `fa926c74f2ab6a0ef69b71bb48bd30810611facf` (#65).
The authenticated stock N64 ROM was used locally. No production code or
matching manifest changed. No new function is allocated to an agent.

## What is verified

Run `python3 tools/engine_contracts.py /path/to/baserom.z64` from the
repository root with the existing research dependencies (including
Unicorn 2.1.4, rabbitizer and rapidfuzz). `--skip-census` runs just the
bounded stock-slice checks. All probes execute original instructions
in isolated synthetic memory. The script only writes reports to ignored
`build/`, never the ROM. It uses the existing `behavior.Machine`,
stock digest and scoped layout/census. No full game, OS, audio driver
or scheduler context is simulated. The few modeled calls are explicit.

Sources reviewed:
- [Task 12](task12.md) and [Mark's #62 review](https://github.com/smeagol44/MKMSZ-Decomp/pull/62#issuecomment-7820326947),
  including the Bridge review in [#64](https://github.com/smeagol44/MKMSZ-Decomp/pull/64#issuecomment-7820809934).
- Canonical [Function Registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md),
  [Memory and Allocation Map](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Memory-and-Allocation-Map.md),
  [Core Runtime](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Core-Runtime-and-Address-Database.md),
  [Sounds and Music](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Sounds-and-Music.md)
  and [Fire stage catalog](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Catalog-Fire.md).
  Retrieved the normal repository Markdown, not the Wiki interface.
- [PS1 Task 3](../../../ps1/task3/README.md), [Task 1 port findings](../../../ps1/README.md#immediate-n64-evidence),
  and canonical [cross-platform comparison](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/N64-PS1-Comparison.md).
  Task 1 already forced zero free heads on both ports for 8005EF5C's
  comparison. The new probes are N64-only; no PS1 address, ABI, stride
  or resource identity was transferred.

## Controller pool, allocator and actor contracts

| Stock N64 entry | Bounded result |
|---|---|
| 80028280 (init prefix) | 65 linked addresses, first 800EED80, last 8010B580, stride 0x720; separate sentinel 80111EAC |
| 8002830C (controller clone) | 65 consecutive returns in a synthetic, uninterrupted allocation sequence; next returns zero with free head zero and unchanged current/list head/count |
| 80028408 (remove) | Removing a non-current child returns it to the free head; the next allocation reuses it |
| 800245A4 (actor allocation) | Returns zero if empty; otherwise removes head, clears all 0x118 bytes, sets the established defaults at +0x88 and +0x90 |
| 80024604 (actor copy) | Copies all 0x118 bytes, including the first link word; not an allocator |
| 80028128 / 800281A0 (prepare / selector) | With an empty actor list both return zero and clear current controller +0x6E0, even if that field previously held an actor |

**Capacity discrepancy:** the Wiki describes 64 controller records. The stock
init loop starts with the address at base+64*0x720, links records
backwards through the first 64 links, and zeroes the link at 8010B580.
The 65th allocation really returns that address in the isolated probe;
the next catalogued address in [symbols.ld](../../../config/symbols.ld) is
8010BCA0, exactly one stride after it. This is direct evidence of 65
linked nodes on that synthetic initialization path, not a claim of 65
safe simultaneous gameplay processes. No scheduler execution, runtime
ownership audit or peak-live-count measurement was done. Reconcile the
Wiki terminology rather than using 64 or 65 as a caller-safety proof.

The controller clone inserts after the current controller without changing
the current pointer. Successful initialization writes only 92 distinct
bytes of the 0x720-byte child. The inherited parent word offsets are
`0x6E0, 0x6E4, 0x6F4..0x718` (inclusive, 4-byte stride). Reused child
+0x680 and +0x6B2 retain poison; the whole controller is **not** copied or
cleared. The child entry, both stack pointers, type and wait count are
set. These are different contracts from the full actor copy and the
zeroing performed by actor allocation. The unbounded stock arena at
8006643C and the audio heap are separate allocators (Wiki); their capacity
does not establish a controller/actor free-list invariant.

Use existing `Controller *controller_clone_alloc(int, Process)` in
[action_calls.h](../../../src/n64/include/action_calls.h), the partial views in
[actors.h](../../../src/n64/include/actors.h), and existing `actor_from_selector`
declaration. Both allocator result families are nullable. Do not
invent a nonnull annotation, blanket clear, or new guard. The existing
actor allocation, preparation and copy definitions in [actors.c](../../../src/n64/resident/mixed/actors.c)
establish the distinct operations above; no additional production
declaration is necessary for this milestone.

### Held Task 12 caller evidence

For each held routine, the exact stock call starts with free head zero.
The bounded slice stops upon entry to 80028794 (the next wait), after
execution of the call's delay slot. A mapped synthetic low page records
store addresses; it does **not** model real N64 address translation,
exceptions or hardware outcomes.

| Scope / entry | Clone call site | Observed low word-store offsets | Required proof |
|---|---|---|---|
| global 80044CB4 | 80044D2C | 0x680 | one free controller when call executes |
| global 80047E10 | 80047F4C | 0x684, 0x688, 0x680 | free controller at each executing phase, not just entry |
| Fire 802EEF98 | 802EF43C | 0x6E0 | free controller at every triggered callback allocation |

The census locates 80044CB4 callers at global 8000CED4 and prison
802EDB1C; 80047E10 at global 80048F6C; Fire is entered from the class-0x22
clone site 802ED38C in its own overlay. Neither the caller relationship,
an empty-head stress test nor an initialized pool proves an exhaustion
path is reachable in actual gameplay or unreachable at those sites.
Fire's parent allocates several callbacks in sequence; the later child
allocation occurs after scheduling/repeated gameplay, so a capacity check
at stage startup alone would not suffice. A realistic proof needs
scheduler/lifetime accounting and peak live counts over paths, including
other spawn families and removal/recycle. Hold all three. Do not
substitute a successful-clone stub as promotion evidence.

## Sound-message contract (80080D40)

The existing [StageSound](../../../src/n64/include/stage_sound.h) 20-byte union is the
correct transport extent and the existing setup writes a word mask of
0x0B. The queue opcode (11) and payload mask (0x0B) are **separate**.

The stock successful send at 80080D40 runs the actual 800845D0,
80084628 and 800845A0 with synthetic queue pointers. With modeled
synchronization helpers, all 20 input bytes are read and copied,
including canaries in unused fields. Four argument bytes precede them.
A pre-full synthetic queue skips payload reads. Do not reduce storage to
a nine/ten-byte prefix or treat the payload as a pointer to a smaller
record. No blanket initialization was added.

The semantic consumer 80080ADC (queue update) and setup decoder
8007E90C were tested over every 9-bit mask plus two high-bit cases:
**1,028 bounded executions**, plus two null-record cases.
The fixture uses synthetic state/descriptor/driver tables, a no-op
driver callback and modeled rate helper returns (80083CBC/80083CC4).
It checks all reads/writes intersecting the payload, not playback.
Both read the four-byte mask, read only these extra byte offsets for
enabled bits, and do not write the payload.

| Mask bit | Payload offsets read | Setup 8007E90C | Update 80080ADC |
|---|---|---|---|
| 0x01 | 4 | yes | yes |
| 0x02 | 5 | yes | yes |
| 0x04 | 6–7 | yes | yes |
| 0x08 | 8–9 | yes | yes |
| 0x10 | 10 | yes | yes |
| 0x20 | 12–13 | yes | yes |
| 0x40 | 16–19 | yes | yes |
| 0x80 | no extra bytes | flag effect | flag effect |
| 0x100 | 11 | yes | no |

The read footprint for mask 0x0B is exactly bytes 0–5 and 8–9
in both consumers. The unused bytes remain fully transported. The
setup-only 0x100 distinction is important: the receiver's update
contract is not identical to all initialization consumers. These
tests do not establish field semantics beyond width/read selection,
nor prove arbitrary masks are semantically valid. Null record is
accepted at these consumer entries in the synthetic tests, not a
valid pointer for a successful 20-byte submit. Existing declarations
and storage are sufficient; retain byte/halfword widths and mask.
Do not label unconsumed bytes as required zero or transfer signatures
from PS1.

### Fire first-send reachability

On a positive-distance branch beginning at Fire 802EF4AC, the
stock slice runs to 80080D40 entry with two distinct stack poison
patterns. Status and RNG/playback/synchronization calls are modeled;
80064EC8 itself and the Fire branch/delay slot are executed.

| Modeled audio status | Bytes changed across two poison patterns before send |
|---|---|
| 0 (not active) | 0–5, 8–9, initialized 0x0B |
| 3 (active) | 4 only; the incoming mask remains unchanged |

Thus the first-send-without-setup concern is real *conditional on*
status 3 and no prior valid buffer. This does not show the condition
occurs on first stock invocation. A prior successful Fire setup
makes subsequent active updates structurally different from an
uninitialized first update.

The canonical descriptor table has 564 ten-byte rows, and slot 0x17A
maps to sequence 0x1C1. It is the only row with that sequence in the
documented table. A bounded literal scan of direct calls to the
known descriptor/sequence wrappers (delay slot and preceding four
words) finds only Fire's own 802EF4B4, 802EF4D0, 802EF4F4 and 802EF508
sites. That narrows the remaining inquiry: establish lifetime of
sequence 0x1C1 across stage entry, Fire process recreation and stop
paths, including computed IDs, other lower-level producers and
queue latency. A nearby literal is not a reaching-definition
analysis; absence of another hit is not proof of exclusive
ownership or an inactive first status. Bridge has its own
unconditional setup and was already reviewed/promoted in #64. Do
not remove Fire's two holds based on Bridge.

## Other affected callers and ownership

The current stock control-flow census yields the following distinct
scoped direct call sites and caller entries absent from the maintained
C/SDK/context catalogs (overlap between rows is expected):

| Target | Direct sites | Non-maintained caller entries |
|---|---:|---:|
| 8002830C | 732 | 113 |
| 800245A4 | 45 | 19 |
| 800281A0 | 40 | 24 |
| 80080D40 | 36 | 17 |

The union contains 144 entries, recorded in
[task13-callers.tsv](task13-callers.tsv) with extent class and scope.
These are research intersections, **not** a new matching backlog,
not proof of a contract violation, and not an estimate of matching
bytes. Some entries have weak boundaries and/or shared ranges; indirect
calls are not exhausted. For example Fire 802EEF98 uses both the
controller and sound contracts; global 8005EF5C touches both allocator
families; Wind 802EE9FC and Earth 802EDF50 have multiple contract
dependencies. No new investigation of Opus's active large functions
was undertaken. The known global 80056A8C reservation from #35 is
marked; other entries are unreviewed, not available assignments.
Mark should check current ownership before any new reconstruction.

## Promotion assessment and preservation

Main after #65 contains 1,640 matching entries and two maintained
nonmatches in `config/functions.tsv`; the live census has 1,723
reviewed extents including SDK/context. All eight promoted Task 12
rows are already in the manifest: global 80004390, 8003CFF4,
80055800, Earth 802ED7A4, global 80003E68, Wind 802F2A68,
Temple 802EE9B8 and Bridge 802EF1AC. Do not repeat these promotions.

The three retained Task 12 trials remain research-only (3,044 bytes
including Fire's 24-byte detached tail). The new evidence confirms
the blockers and provides reproducible contracts, but it does not
justify promotion, additional initialization, or defensive null
checks. No test asserts that the stock path is safe under exhaustive
gameplay. The next high-value experiment is a stock gameplay
free-list watermark/lifetime trace at the three held allocation sites
and Fire's first audio status; coordinate with Mark rather than
running an exhaustive campaign.

Validation: clean-ROM census, allocator/actor probes, three forced-null
slices, 1,028 mask cases and two null consumer cases, successful and
full queue transport, both Fire branch cases with two poisons, and
Python compilation passed. The three stock ROM builds were not
rerun in this narrow research-only patch: no source, assembler,
linker, placement, build, test runner, or match-digest input changed.
Mark's #64/#65 independent checks remain the build baseline.
No ROM, disc data, raw Ghidra project or decompiled source is included.
