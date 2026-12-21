# Omega VIII · Midway engine contracts

> **Delta V status.** Recovered from the unmerged Omega VIII research
> [PR #135](https://github.com/smeagol44/MKMSZ-Decomp/pull/135) (head
> `1eedccdd`) and [PR #136](https://github.com/smeagol44/MKMSZ-Decomp/pull/136)
> (head `2996bbed`). The observations below are as their author reported
> them. Neither PR received a recorded independent review, and Delta V
> could not rerun the private comparisons. Where later campaigns settled an
> entry, a status line says so. See the [disposition report](../campaigns/delta/delta5.md).

These are static comparisons against MKMSZ N64 USA Rev. 0 at
`00d9549`. Addresses and field offsets are hexadecimal. Trilogy here means
the [archive ELF](midway-archive.md). The [retail Trilogy
Rev. 2 ROM](midway.md) has separate findings. Historical names identify the comparison side
only. The MKMSZ checks use [the canonical registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md),
resident instructions, current source, and the [verified PS1 image](../../ps1/ghidra/README.md).
No historical program was run. File names below are relative to
`SEG/GAMECODE` in Trilogy or `CODE` in Windows unless specified.

## Independent anchors for six held or unreferenced entries

The table records a shared role where surrounding control flow, operands
and object accesses agree. The first row is a probable adaptation.
The other rows agree on the listed behavior for valid inputs.
Only independently linked MKMSZ code earns coverage.

*Status at Delta V:* all six entries are maintained C since
[Omega VIII batch 4](../campaigns/omega/08/omega8-gameplay.md) (#126). The comparison
corroborates their boundaries. It was not the promotion evidence.

| MKMSZ N64 | MKMSZ PS1 | Trilogy ELF | Distinguishing evidence |
|---|---|---|---|
| 80030298, 800302AC | 80042288, 8004229C | 80010018, 80010044 | Two consecutive writes to the current animation period. MKMSZ writes 3 or 6 depending on the leaf. Trilogy writes 5 and 9, each after a palette call. |
| 800302C0, 800302D4 | 800422B0, 800422C8 | 80010070, 80010088 | Two different actor slots copied to the same scratch word. The next function consumes that word with signed offsets −26 and −37. |
| 8002B0D4 | 8003CC58 | 8003D7FC | Compare the actor kind halfword with the full incoming word. Return 0x8000 for equality, 0x4000 otherwise. |
| 8002B234 | 8003CDF0 | 8003DA50 | Three attempts. All bits of 0x3000 take priority over all bits of 0x9000. Return 1 or 2 respectively. Every miss waits one tick, even the third, then exhaustion returns zero. |

**Animation.** Windows MKGUYS.C retains both pairs of periods. After a
palette call, one fighter uses 5 and 9, others 3 and 6. The Trilogy
names `stun_speed_3` and `stun_speed_6` therefore predict the wrong
constants for their own build. The two MKMSZ ports omit the palette
call. Neither leaf primes the countdown. The following copies read
+63C/+648 and write +714 on N64, +33C/+348 to +414 on PS1, and
+3BC/+3C4 to +43C in Trilogy. [8002ECC0](../../src/n64/resident/actors/actor_pair.c) publishes
the opposite actor at +63C. Token 11 below publishes the other slot.
The adjustment calls at N64 800302E8, PS1 800422E0 and Trilogy 800100A0
corroborate the right boundary.

Both historical MKANI.C files give these four functions callback slots
15, 16, 18 and 19 decimal. The Trilogy ELF table at 800A2720 confirms
the four pointers and puts the adjustment at slot 2. **MKMSZ has a
different table.** None of those five N64 entries is among the nine
nonzero pointers at 8009F960–8009F980. Corresponding historical uses
support boundaries, without establishing a live MKMSZ invocation.

**Input.** Both MKJOY.C files contain the kind test and three-poll
routine. Trilogy 8003D798, MKMSZ 8002B08C and PS1 8003CC04 precede
the kind test with a time-difference threshold of 65 decimal. The
successors at 8003D828, 8002B0F8 and 8003CC88 select a record through
two pointer lookups and pass zero as the second argument. In MKMSZ, if the result has
low half 0x4000, the caller returns the signed low half of the
original index. Otherwise it returns −1. Trilogy 8003DA0C and 8003DAE0 bracket the poll loop with a
single-sample version and action 0x301 followed by a (2, 4) call. Both
neighbors also occur on N64 at 8002B1F8 and 8002B2B0.

## Process and allocation limits

* Both MKOS.C implementations and [8002830C](../../src/n64/resident/mixed/controller.c)
  splice a child immediately after the current process and set wait to
  one. Consecutive children therefore appear in reverse creation order
  until the list changes. The ordinary traversal can see them in the
  same pass. It must reload its current process after a context switch.
* Trilogy 80059D7C and MKMSZ 80028610 split at mode 3 and restrict
  paused dispatch to type high byte 0x04. Trilogy decrements by one to
  zero. MKMSZ's normal branch subtracts elapsed extra ticks plus one
  and wakes on a signed nonpositive result. Delay units are local.
* MKOS.H declares 94 processes on Windows and 115 in Trilogy. The
  Trilogy initializer 800598F0 links records of stride 0x448. On an
  empty pool 800599B0 returns zero directly for types 0x201, 0x114 and 0x113.
  Other types call an error routine with 16 decimal before the zero
  return path. The Windows source has the error call without these
  three exceptions. MKMSZ has no corresponding call. Its isolated
  [65-node result](../campaigns/tasks/task13.md) cannot prove a free slot at any spawn.
* Trilogy 80001208 and [800245A4](../../src/n64/resident/mixed/actors.c) return zero on an
  empty object list. Both remove, clear and set scale 0x01000100 on
  success. Sizes are 0x70 versus 0x118, and Trilogy has a second 0xFFFF
  halfword default. Windows MKOBJ.C has a conditional dynamic fallback
  under `MEM_OBJECTS`. [List insertion](../campaigns/omega/08/omega8-actor.md) is a separate
  operation. No historical path supplies a nonnull guarantee for the
  [held callers](../campaigns/tasks/task13.md#held-task-12-caller-evidence).

## Animation dispatcher and timing

Trilogy 8000E12C/8000E174 and [80031724/8003174C](../../src/n64/resident/actors/animation.c)
share a 16-bit period, a countdown initialized to one except for 0xFFF,
reload at zero, a nonzero stream-word gate, and selection by actor flag
2. The Trilogy fields are +3F2/+3F4. The N64 and PS1 fields were
[checked separately](ports.md). 0xFFF seeds a long countdown. It does
not disable the decrement. The two corresponding reverse walks at
8000DFF4 and [800315FC](../../src/n64/resident/actors/motion.c) also save a stream cursor,
scan to zero and step backward with a wait per frame.

The flag-set branch links Trilogy 8000D3F8 with MKMSZ 800304C0.
The [known 16-word switch](../../config/switches.tsv) has 15 distinct
destinations. The [open transfer](../campaigns/omega/06/omega6.md) in the intake census
is the **indirect call at 80030700**, separate from the switch jump
at 80030584. It resumes at 80030708 and jumps to the next-token read
at 80030E4C if the callback returns.

| Decimal token | MKMSZ behavior and differences from the historical interpreter |
|---|---|
| 1–5, 8, 9 | Relative jump, horizontal flip, signed adjustments to X alone or both X and Y (80% of the X offset, 85% of the Y offset), immediate frame without sleep, kind-dependent jump and vertical flip. Token 5 returns 0x8001. An ordinary frame returns 0x4001, a zero terminator 0x4002. |
| 6 | Advance the stream, skip index zero, otherwise call through 8009F95C. Indices 1–9 resolve to maintained functions. [1](../../src/n64/resident/mixed/actor_fields.c) and [2](../../src/n64/resident/actors/segment_wp_80028c18.c) consume an additional word for timing and sound respectively. There is no upper-bound check. |
| 7, 13, 15 | 7 and 15 share 80030B54 and discard one word instead of playing a sound there. 13 continues directly at 80030E4C. Transferring the old palette behavior would be incorrect. |
| 11, 12, 14 | 11 installs an auxiliary actor at controller +648. 12 and 14 copy it to +714, align and recursively advance it, then restore the original actor. 12 continues scanning and 14 returns 0x4001. |
| 16 | MKMSZ extension. A separate actor at +650 may be allocated or reused. The older command set stops at 15. |

**Before promotion**, trace each stock script root and callback operand
including recursive cursor changes. At 80030984 the [setup helper](../../src/n64/resident/mixed/combat.c)
calls the nullable selector. The store at 800309A0 through the resulting
actor precedes the palette failure check. At 80030B98 the allocator
result is written to +650 and used for a byte store at 80030BB0
without a null test. Measure actor lifetimes and free-list watermarks at
both sites. Keep the 2,520-byte routine in assembly. *Status at Delta V:* still
in assembly. The current owner question is in [Omega XIII](../campaigns/omega/13/omega13-animation.md). The [pickup replay
for timing](../campaigns/omega/05/omega5.md) covers a particular path through this interpreter.

## Movement, collision and resources

* Trilogy 8000FBE8/8000FC80 and the N64 [forward](../../src/n64/resident/actors/actor_steps.c)
  and [backward](../../src/n64/resident/actors/actor_steps.c) pair index four-byte
  records by actor kind, scale the second halfword by 16, reverse
  sign selection on facing mask 0x10, and return 1 or 2. MKMSZ also sets
  actions 0x305 and 0x307. No shared roster or table length follows.
* Trilogy 8003E470 is a probable relative of the strike path through
  [8002BA04](../../src/n64/resident/unclassified/8002/segment_wp_8002ba04.c) into 8002BADC. MKJOY.C checks
  four defender extents, applies a squeeze and separates blocked and hit
  damage. N64 calls the four extent helpers at 8002BB8C–8002BBD4. The
  player-target path at 8002C9C4 reads chip damage at +B, tests for
  strictly positive remaining health and otherwise falls through to
  the high byte of +A at 8002CA30. Test exact depletion separately.
  The class gate at 8002BB40, alternate victim scan, geometry and
  stage-specific behavior require independent N64 evidence.
* Trilogy 80082130 and [80001530](../../src/n64/resident/platform/pi_transfer.c) cap
  transfers at 0x6000, advance both addresses and poll the final node's
  0x8000 flag. Trilogy clears a callback field and advances by 0x20 bytes
  per node, MKMSZ by 0x1C. Neither the higher-level
  [0x5000 chunk limit](../../src/n64/resident/resources/files.c) nor the Windows MKFILE.C paths
  establish a bound on the [MKMSZ bump allocator](../../src/n64/resident/world/arena.c).

## Unchecked controller lookups

*Status at Delta V:* both functions below now match.
[800258FC](../campaigns/omega/10/omega10-combat.md#rope-contact) and
[80003700](../campaigns/omega/10/omega10-resident.md#tagged-fighter-wait-at-80003700) were
admitted in Omega X (#150) with their own caller and lifetime arguments.
Both reports keep the early loads. The text below is the Omega VIII
view that preceded them.

A controller lookup has a different failure path from a clone.
[80028510](../../src/n64/resident/mixed/controller.c) excludes the current controller and can
return zero. At 800258FC (1,356 bytes), the three full-mask calls at
80025BDC, 80025C8C and 80025D34 use a type derived from 0x180 plus
an index. The first immediately reads +670 at 80025BE4. The next
two load +644 at 80025C98 and 80025D40. Their null checks apply to
the linked value, after the first dereference. Establish the other
controller's presence across these paths from
[80024BA8](../../src/n64/resident/combat/stage_collision.c) before promotion.

Keep the [separate #122 trial](https://github.com/smeagol44/MKMSZ-Decomp/pull/122)
at 80003700 outside coverage as well. Reads at 800038B0 and 800038B8
precede the controller check at 80003900. A guarantee before a two-tick
yield does not establish lifetime after it. Neither issue was reproduced
in gameplay. Changing the checks would change the stock behavior.

## Player request dispatcher

From [PR #136](https://github.com/smeagol44/MKMSZ-Decomp/pull/136) at
`2996bbed`, as its author reported it. Delta V had neither private input,
so none of this was rerun. Its static writer census of 97 map installations
and 37 request stores is superseded by the
[current selector analysis](../campaigns/omega/12/omega12-selector.md), which also handles
annulled delay slots. The [player process](../campaigns/omega/12/omega12-dispatch.md) now
matches as a computed goto with no guard ([Delta I](../campaigns/delta/delta-dispatch.md)).
Only the cross-engine observations below are unique.

Trilogy's MKJOY.O procedure at 8003C2AC is a probable relative of
80028F3C. Both read a controller halfword, clear it and index four-byte
destinations. Both repeatedly install an input map chosen by actor
identity. The call counts below are static sites, not execution frequency.

| Role | Trilogy ELF | Calls | MKMSZ | Calls |
|---|---|---:|---|---:|
| Select input map | 8003D88C | 19 | 8002B05C | 27 |
| Process wait | 80059EB0 | 11 | 80028794 | 35 |
| Animation tick | 8000E174 | 3 | 8003174C | 7 |
| Advance stream | 8000D3F8 | 2 | 800304C0 | 13 |
| Set period | 8000E12C | 1 | 80031724 | 5 |

* **The older guard does not transfer.** Trilogy loads and clears +410
  at 8003C31C and 8003C320, then an unsigned comparison with 22 guards
  the indexed jump at 8003C33C. MKMSZ uses +6DC and the unguarded word
  vector at 8009FA18. Importing the older guard would suppress three
  valid MKMSZ entries (22, 23 and 24).
* **The PS1 port agrees on the table shape.** The US executable's
  8003A674 reads +3DC, clears it at 8003A6C8 and jumps through 800ACC10
  at 8003A6DC. After endian conversion, the 72 map halfwords agree with
  N64. All 25 destinations in each table are distinct, in the same
  relative code order. With both gates zero, isolated executions of each
  dispatcher cleared the request and reached the indexed destination for
  every index 0 to 24, stopping before the first case instruction. No
  case-body equivalence, PS1 load-delay emulation or normal reachability
  follows. This is historical PS1 evidence only, outside current PS1 work.
* **Still open.** No raw word naming 800155C0 or 8002B05C appeared in the
  stock image, which cannot exclude computed calls. The live watch that
  #136 proposed (map pointers, map ranges and +6DC across allocation,
  input, restart and overlay changes) is still the
  [recommended semantic check](../campaigns/delta/delta-dispatch.md).

## Complementary archives

SHA-256 identifies the supplied compressed bytes. Names and dates do
not authenticate a build, authorship or release history.

| Private input | SHA-256 | Practical value |
|---|---|---|
| MK3_source_windows_final_7_29_96.tar.gz | `2607c5fd7ab85df6d6adb273464708a2df3bdd5cc1e55733d46b774d3b2f7c25` | Strong for conditional variants, field roles and ordering. The 81 C files include the engine modules discussed above. |
| MK3_build_windows_1_4_96.tar.gz | `3567e639b1245ddeb75544780305375cdd1dda88ed10b4b87b05933bce3c0b69` | Runtime and DirectX distribution. No standalone C files in the tar listing. Its mk3w.exe differs from both source-tree copies. |
| MK3_source_playstation_4_8_95..tar.gz | `7d7ac8b08141185e3303b9e62ee71901b325b047a31746349870ebabb00ec454` | Psy-Q development tools and samples. Of 131 C files, 129 are under SAMPLE. BIN/MAIN.C tests host messaging and EXEC/CDEXEC.C launches an executable. No game source identified. |

For the Windows distinction, compare the SHA-256 prefixes of
`runtime.7.9.1996/mk3w.exe` (ecd46a4b0615), `exe/mk3w.exe`
(9fde21304a37) and `SETUP/mk3w.exe` (8e12b83f2ec9). The first image
has zero COFF symbol entries. The PlayStation check also inspected
the member names of all eight nested ZIPs and the README/CCPSX.TXT
tool description. For PS1 game evidence, use SLUS_004.76 through
the existing [private analysis workflow](../../ps1/ghidra/README.md).
