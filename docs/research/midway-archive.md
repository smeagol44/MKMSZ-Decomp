# Trilogy object and procedure correlation

> **Delta V status.** Recovered from the unmerged Omega VIII research
> [PR #135](https://github.com/smeagol44/MKMSZ-Decomp/pull/135) (head
> `1eedccdd`). Counts below were measured by its author at `00d9549`
> and at the end of Omega VIII batch 12. Neither has a recorded
> independent review. Delta V ran the synthetic tests only, because the
> private archive was unavailable. See the [disposition report](../campaigns/delta/delta5.md).

The strongest common code is in the audio library. The supplied Trilogy build
provides independent function boundaries even for local routines absent from
the final ELF symbol table. It also exposes substantial differences outside
audio. All conclusions below are static. Only independently compiled MKMSZ C
verified against stock can change coverage.

## Reproduce privately

Use the [N64 dependencies](../../README.md#build), the clean USA Rev. 0 ROM and
the original compressed archive. Keep the inputs and local output private.

```sh
python3 tools/midway_archive.py "$ROM" "$TRILOGY"
python3 tools/midway_archive.py "$ROM" "$TRILOGY" --unmatched
python3 tools/midway_archive.py "$ROM" "$TRILOGY" --details
python3 tools/midway_archive.py "$ROM" "$TRILOGY" --inspect 8007DF64
PYTHONPATH=tools python3 -m unittest discover -s tests -p 'test_midway*.py'
```

[The scanner](../../tools/midway_archive.py) hashes the compressed archive
before parsing and reads only selected regular members in memory. It never
executes a member. The identifiers pin the supplied copy. Its chain of custody
and relationship to any particular retail revision are unverified.

| Input | SHA-256 |
|---|---|
| MKTRILOGY_source_N64.tar.gz | `112fa1859bf540c43f0bb1048ca861aae4d4f2dd4ab01cf202207d3ebda1b393` |
| MKTRIL~1/MAKE/MKTRIL~1 | `05cc5d40c776723b710ebb68ae709514b97e4049e66962148f884cfbb14fb277` |
| MKTRIL~1/SEG/GAMECODE/WESSLIB.O | `9994a3c059e535b2fd8fa1c739208cc10bfdb6ff4353c76bb45d6da4cbe7153b` |

## What the comparison establishes

1. The kernel ELF contains 3,596 resident function symbols, including
   microcode markers. Its linker map limits the CPU input to 0x9D400 bytes at
   80001050. Among 71 top-level GAMECODE objects, 49 have a common placement
   for **all** their defined text functions and agree across their entire
   linked text after relocation masking. Eleven have no such functions, ten
   fail placement and one fails the text check. For example, WESSLIBD.O and
   U64MAIN.O fail placement. Treating every file as one build is unsafe.
2. The ELF often gives zero symbol sizes. Use the object ECOFF `.mdebug`
   file descriptors and matched procedure/end records to recover 2,895
   explicit extents. Check the procedure count and every public start.
   For WESSLIB.O all 177 public starts imply 800878F0. Debug records identify
   278 procedures. Skipping local records would fold 8008B7CC into its
   predecessor, hiding the 612-byte peer of MKMSZ 80080ADC.
3. Search every aligned position in the nine mapped CPU windows, preserving
   bank identity and excluding runs crossing a window boundary. The longest
   literal run seeds the search. Compare every word, masking only the low
   26 bits of an R_MIPS_26 site and low 16 bits of HI16/LO16 sites from the
   object. Branch displacements, register choices, field offsets and other
   constants remain significant. WESSLIB.O has 489, 952 and 966 of these
   relocations respectively. Pair high and low halves by relocation order,
   symbol and register, respecting signed low halves. Unpaired low halves
   contribute no pointer evidence.
4. Check internal reference offsets. Compare direct jumps, direct calls and
   paired code addresses against the independently located destination
   bodies. For data, require agreement in both directions from other
   unambiguous resident hits. This tests use of shared storage. It does not
   establish calling conventions, target lifetimes or the values stored.
   Unchecked external destinations and indirect calls require local review.

### Reading the results

`--details` includes rejected pairs. A `unique` pair has exactly one hit in
each direction and no detected conflict. Repeated signatures can survive
as `graph` or `data` only when exactly one pairing remains on both sides
and an independently located reference supports it. The counts distinguish
relocation sites, changed words, supported code references, shared data
addresses and conflicts. An `ambiguous` pair remains unresolved. A
`conflict` violates the one-to-one mapping hypothesis. Different releases
may legitimately target different code.

At merged intake `00d9549`, 2,848 procedures meet the 16-byte search minimum.
225 have at least one raw hit. The resulting WESS leads break down as follows.

| Evidence | In the C manifest | Outside it |
|---|---:|---:|
| Unique body | 117 | 44 |
| Graph | 10 | 12 |
| Shared data | 6 | 2 |
| Total procedures | 133 | 58 |
| Total bytes | 24,932 | 11,668 |

A separate unique 56-byte save routine belongs to maintained assembly.
`--unmatched` selects leads outside the current manifest, context and
external SDK intervals. It includes holds. The two selector holds account
for 1,232 of the 11,668 bytes above. The note column carries existing
[review annotations](../../tools/gap_audit.py). Always recheck ownership,
callers, uninitialized data and C semantics before promoting a candidate.
These results supply no count of unused or reachable functions.

### Results across consecutive procedures

The scanner independently searches 13 selected runs covering 167 procedure
records. Each has one placement with all internal relocatable code references
at consistent relative offsets. Each run starts from an archive address and
procedure count. No MKMSZ start is supplied to the search. Use `--inspect`
with a resident MKMSZ start in a run to see the individual archive peer and
ordered reference pairs. Short or repeated functions gain boundary evidence
from these runs. The runs overlap the single-body results and earn no
additional credit.

| Archive start | MKMSZ start to exclusive end | Procedures | Distinguishing evidence |
|---|---|---:|---|
| 80088BF8 | 8007DEE8–8007E050 | 5 | Both getters precede the release and unload bodies |
| 80089EAC | 8007F19C–8007F458 | 5 | Stop by sequence, with the 512-byte queue consumer |
| 8008A2F4 | 8007F5E4–8007FA70 | 5 | Registration and deletion between a consumer and two getters |
| 8008BE2C | 80081148–80081404 | 5 | Stop by handle, with its own 512-byte queue consumer |
| 8008C0F0 | 80081760–80082F44 | 27 | Complete handle group including the held selector |
| 8008D96C | 80082FE8–800834BC | 17 | Six local actions and the parameter wrappers |
| 8008DFB0 | 80083600–80083B6C | 5 | Release, two getters, configuration and creation |
| 8008E520 | 80083B70–80083EE0 | 27 | Full support module ending with four short entries |
| 8008EAD0 | 80084860–80086024 | 40 | Variable-length values, driver commands and sequence engine |
| 800908E8 | 80086688–80086FB8 | 12 | Driver, track mute and pitch control |
| 80092200 | 80087FA0–80088970 | 13 | Load and free routines |
| 80092BD0 | 80088970–80088B08 | 3 | Sequence lists |
| 80092D70 | 80088B10–80088CB8 | 3 | Sequence ranges |

* 8007DF64 and 8007DF74 each have eleven isolated placements. In order
  they load 800A7F94 and 800A7F98. The first is also used by 8007DF84.
  [The MKMSZ loader](../../src/n64/resident/audio/wess/wess_load_bank.c) assigns the base and final
  cursor independently. In the other getter pair, 80083694 alone maps
  archive slots 800F6F54/58 to 800A7FC4/C8, separating 80083650/60.
* 8007F1C0 and 8008116C have the same masked signature. In each 700-byte
  run the first two entries call the adjacent preceding 272-byte function.
  The scanner checks this relation separately in both builds. MKMSZ
  [8007F08C](../../src/n64/resident/audio/wess/wess_queue_event_stop.c) compares the sequence and uses
  opcodes 1 and 13. [80081038](../../src/n64/resident/audio/wess/wess_queue_tag_stop.c) compares the
  handle and uses 10 and 14. The preceding callees themselves differ
  from Trilogy under the strict test.
* The two 240-byte loops at 80081C44 and 80081D34 differ in which
  parameter routine they call, 80082DE8 versus 80082B7C. The 32-byte
  80081C24 also fits an unrelated memory wrapper until the target of
  its call is checked. Eight 44-byte wrappers between 80083174 and
  800834BC share the same send routine. Their paired callback addresses
  separate all eight. Calls alone cannot separate them.
* The final four support-module sizes are 12, 16, 24 and 8 at 80083EA4,
  80083EB0, 80083EC0 and 80083ED8. Only the middle two meet the isolated
  screen threshold. The 880-byte ordered comparison stops before 80083EE0.
  Two identical 48-byte archive copy routines also fit 800845A0. The
  single-body comparison leaves that identity open.

## Contract implications and limits

The archived WESSAPI.H trigger description (lines 313–333) fits the
[20-byte MKMSZ view](../../src/n64/include/track_params.h) and the independently tested
[consumers](../campaigns/tasks/task13.md). The donor interpretations for offsets 4, 5, 6,
8, 10, 11, 12 and 16 are volume, pan, patch, pitch, mute mode, reverb,
tempo and timing. The layout correspondence is stronger than the names.
MKMSZ setup reads byte 11 under mask 0x100. Update omits it. The donor
documents mute modes 0 through 7, but the [Fire first send](../campaigns/omega/02/omega2-parameters.md)
can transport retained stack bytes. The 80080ADC and 80082B7C shift
holds were settled in
[Omega XVII](../campaigns/omega/17/omega17-audio.md#the-shift-count) without a bound.

The registration declaration at WESSAPI.H lines 468–469 suggests a
byte marker and a halfword value for the callback. The 256-byte registration,
304-byte deletion and 292-byte command bodies independently match their
respective peers. All three reference 800A8027. The candidate type still
requires stock argument checks. A compatible installed target and a live
callback in a particular session cannot be inferred from the header.

The [Windows source archive](midway-contracts.md) adds corroboration.
In its CODE directory, WESSAPI.H lines 195–215 agree on field order,
widths, masks and the intended mute range. WESSAPI.C lines 1745–1810
contain the same registration asymmetry as MKMSZ. The inactive record
gets the marker, current value and callback, and the count increases.
The record's active flag remains unset, although deletion checks it.
Preserve that behavior. WESSAPI.C lines 176–190 also put the base and
end getters immediately before release. WESSARC.C retains the driver
count, data open, read and close order in two configurations. The
platform-specific read paths differ. The Windows code is conditional on
`BLOCK_SOUND_WESS`. Its presence in this archive cannot establish execution
in a shipped Windows build.

For scheduling, a separate comparison uses the [retail study](midway.md)
normalization for calls and register copies on the four context routines.
It then matches the complete direct-call counts into those four entries
from MKOS.O against the maintained controller unit. This identifies
initialization, self-removal, dispatch and sleep. The archive and retail
Trilogy addresses differ. The hooks, field layout, allocation failure and
timing remain platform-specific. See [the contract study](midway-contracts.md).

As a separate negative check, inspect the procedure records at the
wessarc.c to funqueue.c transition in all five WESS object variants.
GAMECODE, GAMECODE/TEMP, AUDIO and CHARDATA each contain WESSLIB.O,
and GAMECODE also has WESSLIBD.O. In every case the eight-byte close
routine immediately precedes a 48-byte copy routine. None supplies
the missing 80083EE0–800845A0 group. Only the GAMECODE WESSLIB.O
placement enters the reported counts.

The isolated search found no strong gameplay C pair outside WESS.
Recompilation, layout and changed call sequences can defeat this strict
comparison. For gameplay, use the independently anchored callees and
field relationships in [the contract study](midway-contracts.md).
No archive component is a build dependency.

## What changed during Omega VIII

Run the same scanner from two checkout roots with their respective
manifests. For the first command set TOOL to the absolute path of
this checkout's `tools/midway_archive.py` and run it from a clean
00d9549 checkout. The second command runs from the end of
[production batch 12](../campaigns/omega/08/omega8.md). Use absolute private input paths.

```sh
(cd "$INTAKE_DIR" && python3 "$TOOL" "$ROM" "$TRILOGY" --unmatched)
python3 "$TOOL" "$ROM" "$TRILOGY" --unmatched
```

The 191 placements are stable. **54 of the original 58 outstanding
bodies now match as independent C**, adding 8,904 bytes. The final
manifest covers 157 unique, 22 graph-supported and eight data-supported
placements (33,836 bytes). The other campaign matches have additional
sources of evidence. In particular, the [voice start](../campaigns/omega/08/omega8-audio.md#voice-start)
differs in both size and arithmetic. The [status](../campaigns/omega/08/omega8-status.md) and
[active-slot](../campaigns/omega/08/omega8-active.md) groups are absent from the checked
Trilogy objects. Keep those evidence classes separate.

The last four strong placements, 2,764 bytes, are exact C since
[Omega XVII](../campaigns/omega/17/omega17-audio.md). The table keeps what was
asked of them. The producers and callers it names are **still unknown**.

| MKMSZ | Bytes | Next evidence needed |
|---|---:|---|
| 80080ADC and 80082B7C | 1,232 | [Shift count](../campaigns/omega/02/omega2-parameters.md#selector-shifts-retained-in-assembly) valid on every path, including the retained Fire payload, or a defined expression with exact output |
| 80083694 | 1,240 | [Slot and per-slot capacities](../campaigns/omega/08/omega8-edit-space.md) for an actual caller. Both synthetic overrun scenarios must be addressed. |
| 80084C44 | 292 | [Active marker producer and callable target](../campaigns/omega/08/omega8-api.md#registration-does-not-activate-a-record) including argument and lifetime checks |
