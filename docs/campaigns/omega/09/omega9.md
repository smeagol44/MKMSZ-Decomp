# Omega IX · What the matching code explains

From `ee878e8` through [the audio review](https://github.com/smeagol44/MKMSZ-Decomp/pull/146),
the same 2,108 scoped functions reproduce 612,340 of 811,908 mapped CPU
bytes (75.42%). This campaign adds no binary credit. It puts 823
function reviews and 295 individually documented type, field and signature
facts under version control. Earlier research is included in those counts.

## How to read the result

The [review standard](../../../semantics.md) requires evidence for a purpose and
contract. Read the contract and limits together, particularly before
reusing a type or porting behavior. The [tracker](../../../../tracker/README.md)
joins the evidence to each exact C tile. Its semantic history starts at
zero recorded reviews. The team already knew considerably more at intake.

| Classification | Functions | Matching bytes | Share of matching bytes | Descriptive | Numeric |
|---|---:|---:|---:|---:|---:|
| Established | 666 | 182,140 | 29.74% | 664 | 2 |
| Partial | 157 | 55,544 | 9.07% | 83 | 74 |
| Unclassified | 1,285 | 374,656 | 61.18% | 5 | 1,280 |
| Total | 2,108 | 612,340 | 100% | 752 | 1,356 |

At intake, 1,973 names started with `func_` and 24 more ended in
an address with a stage prefix. That leaves 111 descriptive names
(5.27%). After 641 [reviewed renames](../../../../config/semantic-renames.tsv)
the count is 752 (35.67%). All new names are project descriptions.
No original MKMSZ name is claimed. Of the new names 565 have established
contracts and 76 describe an operation whose wider purpose remains partial.

For example, Wind `802F2DA8` has an established item request under a
numeric label. Conversely, the name `draw_inventory_panel` tells the
reader where the meters and menus are drawn. The source of the countdown
on that screen remains open, so its review is partial. Existing descriptive
names such as `fire_script_0` earn no automatic review credit.

## Evidence by review

Each scoped start belongs to one row. Shared headers can affect several rows.
The linked reviews give the target observations, probes, comparisons and limits.

| Review | Established | Partial | Reviewed bytes | Renamed | Renamed bytes |
|---|---:|---:|---:|---:|---:|
| [#141 · Transfers and packages](omega9-resources.md) | 37 | 1 | 6,340 | 22 | 5,044 |
| [#142 · Stage triggers](omega9-stages.md) | 73 | 44 | 89,948 | 97 | 83,560 |
| [#143 · Display and geometry](omega9-graphics.md) | 84 | 5 | 35,036 | 83 | 34,184 |
| [#144 · Inventory and image slots](omega9-pickups.md) | 91 | 7 | 23,320 | 67 | 16,504 |
| [#145 · Actors, input and scheduling](omega9-actors.md) | 111 | 45 | 29,576 | 74 | 19,260 |
| [#146 · Audio](omega9-audio.md) | 270 | 55 | 53,464 | 298 | 52,904 |
| **Total** | **666** | **157** | **237,684** | **641** | **211,456** |

The [contract tables](../../../../config/contracts) document 43 types, 190 fields
and 62 signatures. These counts have no inferred denominator. Useful
connections between the reviews include the following.

* PI uses 28-byte nodes and splits at 0x6000 bytes. Even a zero-length
  request submits one node. The blocking producer polls completion only
  on the final node. The compressed-input buffer has a separate 0x5000 limit.
* The 60-byte trigger record links geometry, scanning and dispatch in the
  eight banks. Wind calls its event handler with one record. Fire can use
  a different depth test. The Earth pickup callback, use gate and applied
  item state are three different actions.
* A display list and its framebuffer have independent availability.
  The SP notification can mean that graphics finished before a yield
  took effect. Resuming work requires the yield result.
* Menu removal tests the use callback's return. An effect can be applied
  while retaining the item. Wind's three masks are 1, 4 and 2 in ID order.
  Synthetic duplicate slots satisfy some checks. Their reachability in
  ordinary play is unproven.
* The assembly caller at 8003C5CC consumes two controller service returns
  formerly declared void (80001C90 and 80001CBC). Restricted scheduling
  decrements only class 04xx and requires exact zero. An initial zero
  becomes FFFF. Pool exhaustion and unchecked clone behavior remain intact.
* Event ID, tag, one-based reservation handle and track index are distinct.
  The inherited Midway procedure order supports the stream position query.
  MKMSZ open, read and seek update the word it reads. A donor label alone
  would not establish either the contract or the original name.

## Measuring readability edits

The [definition comparison](../../../../tools/semantic_diff.py) runs on two trusted
checkouts with identical matched extents, units, compiler selections and
digests. It expands macros with the [source audit](../../../../tools/source_audit.py)
and compares parsed C definitions including parameters. It reverses only
approved identifier changes for comparison, including references from
other functions. Numeric imports that must remain neutral across banks
are left alone. It ignores comments, formatting and stripped assembly
constraints. A type change confined to a separate declaration may thus
be missed. Expanded macros can affect several bodies. This measures the
extent of edits, without grading their quality or proving equivalence.

| C change | Functions | Matching bytes |
|---|---:|---:|
| Assigned a name | 641 | 211,456 |
| Definition changed beyond those spellings | 445 | 152,704 |
| Both changes | 395 | 143,464 |
| **Distinct functions with either change** | **691** | **220,696** |

All 691 have review rows. A caller that only follows a spelling change
adds nothing to these figures. The [receipts](../../../../tracker/records/semantic-history.tsv)
track naming and classification separately at each milestone.

Run from the proposed campaign tip with the research dependencies installed.
Keep the intake worktree separate from the current build.

```sh
git worktree add --detach ../az-ix-intake ee878e851eb84629878a8ec377c313b9ab8fdc21
(cd ../az-ix-intake && make quality)
python3 tools/semantics.py
python3 tools/semantic_diff.py ../az-ix-intake --list
make quality
python3 tools/source_audit.py --against ../az-ix-intake/build/source-audit.json
python3 tools/progress_dashboard.py --check
python3 tools/tracker_data.py --check
make test
```

## Preservation and open work

The verification [receipts](../../../../tracker/records/evidence.json) identify the
last source batch, `38c9ae38107e8c249373f1c8b1af5f4dde9792b9`.
The later reporting changes have no target C or compiler input changes.

* Each source batch ran `make n64-check` on its production inputs with
  the private stock image, external SDK and retained intake report.
  Assembly, mixed and external SDK images each compared equal to USA
  Rev. 0, SHA-256 `9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6`.
  Mixed and external function reports agreed. Census and dashboard passed.
  Test fixture and audit follow-ups left target inputs identical. Each
  final source revision passed report checks against its predecessor,
  intake and pinned Omega VI (`c4710c7`). No register constraint was dropped.
* For private reproduction follow the [build instructions](../../../../README.md#build)
  in both worktrees. Retain the intake `build/functions-O2.json` outside
  the next build. Pass its absolute path as `PREVIOUS` to `make n64-check`,
  then use `python3 tools/verify_growth.py --omega6` with the pinned report.
  The [tracker checks](../../../tracker.md) and media-free suite are separate.
  Each source PR passed 229 tests at its reviewed head. See the
  [final source run](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/50584024390).
* The private checks included 318 linked C comparisons, six pickup scenarios
  with 252 observations and a detected negative control, 3,332 paired inventory
  cases, 65,536 paired animation period cases and nine projection, projectile
  and step entries per platform. The subsystem reports separate
  stock data scans from synthetic guest state and stubbed services.
  They establish no full-game timing or unconditional allocation guarantee.

On the same 1,172 units, GCC 14.2.0 and pycparser 3.00 on Linux x86-64,
coarse signature disagreement groups fell from 127 to 118 and storage
disagreements from 69 to 57. The comparison found no new disagreeing
shapes after scoped name reconciliation. There are still 22 unresolved
storage names. Nonliteral shift sites increased from 96 to 116 and
require individual reasoning about bounds. The checks retain 67 constrained
functions spanning 57,828 bytes.

The [host syntax probe](../../../../tools/portability.py) uses freestanding GNU99
with both pointer widths. Rejections stayed at 19 for `-m32` and rose
from 891 to 902 for `-m64`. Fourteen more units include target-size checks
for actors, controllers, draw nodes, uploads or palette cache records.
Three units ceased failing. Keep the layout checks and use explicit guest
addresses for a host implementation. The strict alignment diagnostic
counts fell from 460/486 to 402/428. These probes do not link a host game.

**Next decisions.** Trace the effect records used by Fortress 802ED6FC,
the secondary flags in Wind 802EE9FC and the inventory countdown at
global 800728B0 before upgrading those partial entries. Investigate the
owner of 802E7D98, the audible effect of command 15 and the shift bounds
at the two [selector holds](../02/omega2-parameters.md). Among unclassified
matches, Earth 802F2038 (3,932 bytes), Wind 802F0E7C (3,828), global
8001205C (3,496) and Temple 802EFCC4 (3,156) are large candidates for
caller and data-flow review. Size supplies priority only.
