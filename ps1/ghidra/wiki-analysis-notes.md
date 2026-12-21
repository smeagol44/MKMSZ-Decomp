# Canonical Wiki follow-up to PS1 Task 2

Reviewed [PS1 Research](https://github.com/smeagol44/MKMSZ-Randomizer/blob/09c96fd6dbd3e73ce7c227c7ab6708040158d4a9/wiki/PS1-Research.md) and
[N64–PS1 Comparison](https://github.com/smeagol44/MKMSZ-Randomizer/blob/09c96fd6dbd3e73ce7c227c7ab6708040158d4a9/wiki/N64-PS1-Comparison.md) using GitHub's normal
repository file retrieval at commit `09c96fd6dbd3e73ce7c227c7ab6708040158d4a9`. Both are accessible from
`smeagol44/MKMSZ-Randomizer/wiki/` (the directory inside the repository).
The source blob IDs are recorded in [wiki-landmarks.json](wiki-landmarks.json).
The Wiki remains the semantic evidence owner; this is a local index, not a
replacement for the research or a claim of new reverse-engineering results.

## Reconciliation

The Wiki's load address, executable entry, declared payload end, initial
stack and overlay base agree with the existing authenticated PS1 manifest.
The eight stage images and their digest-guarded mapping remain unchanged.
The interval beneath the stack is **not certified free**. The Wiki also
distinguishes its PS1 conclusions as static unless otherwise noted; this
must not be converted to runtime proof simply because Ghidra produces C.

The [Task 1 ports study](../../docs/research/ports.md) already establishes the eight
stage loader paths and checks the PS1 size table at 0x80013264. It also
records cross-platform pickup callback tests. Task 1's 100-pair panel
already includes two Wiki oracle locations (inventory insertion and text
width), and the 0x80041BF0 enemy-chain candidate. Do not duplicate those as
newly verified entries. The Wiki's remaining landmarks are useful navigation
and data-ownership evidence, not automatic function seeds.

## Relevant analysis findings not indexed by Task 2

| Area | PS1 landmarks / context | Analysis implication |
| --- | --- | --- |
| Resource directory | Location 0x80012F28; sizes 0x80013264; 207 entries | Structured resident data: 28 movie references with zero directory size and 179 matching resource-file sizes. The 207 directory records are not an ISO filesystem file census. |
| Selector | 0x8002A688, confirm 0x80031E98, call site 0x8002A9E0; index 0x800D8150, label table 0x800AC40C | Distinguish a call site from a function entry, and runtime globals from file-backed code. Shared label order is not validated stage activation. |
| Pickups | 0x8005499C manager; callback group 0x800547CC–0x80054960; resource root 0x800D82F4 | 84 ordinary locations and 0x30-byte grammar provide structure-recovery leads. Callback addresses are individual hints, not a contiguous code extent. ID 0x25 is not a stock pickup. |
| Inventory | 0x800ACE28, insertion 0x8004C0B0 | Ten words, already tested by Task 1. Treat resident mutable data separately from code. |
| Enemy streams | Starts 0x80010000–0x80010F64, opcode table 0x80013940; pointer 0x800D7E80 | **These stream starts are resident data even at the base of the loader's CODE block.** No new stream end/boundary is asserted. The four reported evaluator/actor-chain addresses are code leads. |
| Test characters | 0x800AC43C (25 × 0x1C records); names 0x800AC6F8; generic resource/palette table 0x8009034C | Strong data-region candidates: record table fits the reported names start. Keep test type 0x12 distinct from genuine enemy type 0x11. |
| Save | 0x80090B94 checksum, 0x80090BCC initialization; 0x900 image, 0x78 records | PS1-specific save layout/checksum, never transplant N64 header CRC or save assumptions. The Wiki identifies ten inventory words and several progression globals; player HP is a structure field, not a stable save global. |
| UI/text | 0x8004ACD4, 0x8004A920, 0x8004AEEC; candidate 0x80049530 | Text width has a Task 1 oracle. The partially mapped UI location is not a certified persistent HUD hook. |

Known data spans for the two resource tables (207 four-byte records each),
selector label pointers (11 four-byte pointers), inventory (ten four-byte
words) and test-character records (25 × 0x1C bytes) are recorded. The
resource location/size table adjacency agrees with 207 × 4 bytes; Task 1
independently checked the size table's stage words. These are arithmetic
extents derived from the recorded layouts, not newly revalidated full table
bytes or exhaustive type definitions. All unsized data anchors are only
points, never presumed extents between adjacent addresses. Use them for
review of code/data classification and future guarded Ghidra metadata;
do not mark entire estimated intervals non-executable.

### Strong cross-platform data lead: type-0x12 control/AI records

The Wiki reports these specific data correspondences:

| PS1 data VA | N64 data VA | Concept |
| --- | --- | --- |
| 0x80010FC8 | 0x800AF340 | Per-type control/AI table |
| 0x800114E8 | 0x800AF860 | Type-0x12 list |
| 0x80011554 | 0x800AF8CC | First type-0x12 condition record |
| 0x80012B08 | 0x800B0E80 | Common descriptor sentinel |

The reported endian-equivalent/matching descriptor data is a valuable
candidate for independent structure and data-reference checks. The evaluator
chain reported in the Wiki (0x80075B84, 0x80075C6C, 0x8003D6BC, 0x8003D7AC)
is a separate code investigation. There is no established equivalence of
the evaluator bodies or signatures. Type 0x12 refers to an alternate-palette
Sub-Zero-family test/AI actor; type 0x11 uses the distinct Undead Scorpion
resource. The published research explicitly does not establish a
player-reachable spear/teleport path for type 0x12. Do not interpret these
spatial/condition records as player move-command strings.

Descriptor offsets 0x22AD8, 0x2C084 and 0x20FC8 correspond across platforms,
but their surrounding bytes and resource IDs do not automatically match.
The Wiki's PS1 type-1, type-9 and type-A resource slots are 0x800D7F98,
0x800D8200 and 0x800D81EC respectively. Resource residency and runtime
activation remain independent platform investigations.

## Use in Ghidra agents

```sh
CLI=ps1/ghidra/psx_analysis.py
python "$CLI" --work "$WORK" wiki 0x80010000
python "$CLI" --work "$WORK" wiki 0x800114E8
python "$CLI" --work "$WORK" wiki 0x800D8150
python "$CLI" --work "$WORK" wiki 0x8004AEEC
```

The read-only command lists 63 landmarks from the reviewed pages, with
separate kinds for code hints, approximate code locations, call sites,
data anchors/ranges and globals. It exposes the pinned source paths and
target EXE identity. No game media or Ghidra project is required; the
required `--work` argument is unused by this particular command for
compatibility with the existing CLI. File offsets are calculated for
file-backed resident data only; addresses in startup-cleared file-backed
RAM are annotated separately. Runtime-only RAM is not in the resident
file-backed range (for example, selector index 0x800D8150 and pickup
resource root 0x800D82F4); those landmarks return a null image and file
offset rather than inventing executable ownership. The existing
`query resident` and `graph` preserve their exact-image checks, so
use `wiki` for these globals and trace their references through code.

The index does not authenticate actual game bytes, change Ghidra names,
types, disassembly, function bodies or database state. The new lookup
checks the selected manifest against the target, not the underlying media.
The Task 1 oracle-seeding criteria and panel denominator remain unchanged.
In particular, never treat a `wiki_static` record as automatic permission
to create a function. Use read-only queries for code hints and record
exact-entry/interior/undefined separately; compare any new body boundary
or data-type claim against the clean executable and independent evidence.
Use the AI data correspondences as separate data anchors, not as function
pairs. The same N64 number is never an address in the PS1 address space.

Follow-up validation: both canonical Markdown files read successfully at
the pinned revision; the existing pure Python suite and the added
landmark lookup test pass (3 tests). The original Task 2 full Ghidra
validation is not repeated because this is read-only metadata and
documentation. No N64 builds rerun or changed. No new independent
byte-level or runtime verification is asserted.
