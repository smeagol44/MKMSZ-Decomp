# Atlas I · Architectural consolidation

[PR #163](https://github.com/smeagol44/MKMSZ-Decomp/pull/163) compares
`atlas/architecture` with merged `3483f6a` (Prism II). The change keeps
all **2,253 exact functions and 721,472 of 811,908 mapped bytes (88.8613%)**.
There are zero maintained nonmatches. No new function, SDK contribution,
semantic classification or matching milestone is claimed.

## Review guide

| Checkpoint | What to inspect |
|---|---|
| `fdf37c8` and `2ccfb52` | The placement guard and the move of 1,288 C files and 110 headers as unchanged blobs. The unit key survives a directory move. |
| `0923f8b` | The only production regrouping. Review [the 78 transitions](../../../config/unit-migrations.tsv) against manifest order, profiles and accepted digests. |
| `64828b2` and `99764ac` | Probe and test packages, campaign archive, host fixture paths and nested tracker evidence. |
| `0eda824` and `92174d3` | Writer cache invalidation, historical package provenance, import-independent assembly export and the scoped census test. |
| `924f7a7` and `83f4ed0` | [Contributor guidance](../../architecture.md) and the [reproducible inventory comparison](../../../experiments/atlas/inventory.py). |

The original local identifier `20d8b84` was unavailable at intake. The
published branch is the basis for review. This report supersedes the draft
checkpoints. Mark's independent decision and the owner's merge are separate.

## Why these boundaries

A bank determines how to resolve code and data. A folder helps locate it.
Resident code has 1,037 units grouped by established subject or a cautious
fallback. Each of the eight stages owns a separate overlay directory
(195 units together). Six existing units still span scopes. Splitting
them without peer and relocation evidence could change compiler output.
The 110 headers share one include root so period builds, standalone trials
and host fixtures use the same quoted names. Startup and context assembly
remain separate from generated listings.

The [manifest](../../../config/functions.tsv) identifies functions by
scope and start. The unique C stem selects its compilation unit. The
[resolver](../../../tools/source_tree.py) also understands flat historical
trees. It checks collisions and bank placement. Both promotion paths use
exclusive file creation and invalidate the cached index after adding a
unit. The N64 matching denominator, symbols, layout, compiler exceptions,
digest ledger and address ranges are unchanged.

The PS1 tree keeps its media, overlay, Ghidra and correspondence workflows.
Native experiments retain explicit host fixtures. Neither becomes part of
the matching compile. Common behavior needs evidence on both machines
before extracting shared code. No PC runtime or shared layer was added.

## Consolidation decisions

The 28 groups combine 78 previously single-function GCC units (16,132
existing bytes). Of these functions 73 are resident and five are Prison
triggers. Sixteen groups have two members, six have three, three have
four, two have five and one has six. Examples include display lists, PI
transfer, enemy polling, texture paths, inventory panels and Prison zoom.
The unit count fell from 1,288 to 1,238 and single-function units from
1,123 to 1,045. A low file count alone gives no reason to combine code.

Each selected group was tried with the period compiler and linked against
the individual accepted hashes. The migration guard admits only the
recorded previous key, current key, scoped start and digest. It does not
permit an arbitrary move, a reversal or a changed function. The manifest
and complete compiler reports differ only in those 78 unit fields.
Function status, scope, order, start, end, compiler, names and linked hashes
are identical. The effective assignments remain 1,976 GCC and 277 IDO.

Two trial combinations failed host syntax screening. The proposed
`enemy_repetition` group exposed conflicting return types for
`enemy_count_repeated_action`. The Temple trigger 13 trial used
`controller_wait` and `controller_exit_current` without visible prototypes.
Both remain separate. An additional two-function `kind12_fragments` trial
passed the isolated check but was left out of the published grouping.
No rejection reason was recorded. Its functions at global `80040A4C` and
`80040BC8` retain their own units. Isolated success gives no extra credit.

### Reporting changes

The [subsystem map](../../../tools/coverage_map.py) derives some display
categories from unit names. Of 71 changed assignments, 70 left
`unclassified_segments` for graphics/resources (27), decisions (11),
state/panels (9), pickup/inventory (7), motion/combat (6), utilities (4),
animation/actions (4) and math (2). Global `8003AEE8` moved from
motion/combat to state/panels with its window-trigger peers. These are
display categories. No function changed linker bank or semantic status.

The tracker resolves nested evidence and reports the current inventory.
The semantic ledger retains 1,070 descriptive names, 1,124 established,
276 partial and 853 unclassified matches. The semantic history records
changed evidence inputs. Matching history and its denominator stay intact.

## Verification record

### Private media

Independent clean worktrees at `3483f6a` and `99764ac` ran `make n64-check`
with stock N64 USA Rev. 0 and ultralib
`e24c836796df4bf520ff8b11a5c9d2cea3a66cbd`. Assembly, mixed and external
SDK images on **both** sides compared byte for byte with the clean input.
All six SHA-256 values equal
`9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6`.
Census, label-vector check and scan, progress, dashboard and mixed versus
external report equality passed. The saved intake report was also compared
with the fresh main report and the growth check was rerun against that
fresh copy. Zero functions and zero bytes were added or lost.

| Report | SHA-256 of both compiler runs |
|---|---|
| Main | `502b28b4e5ecc759ca35409eb4b0ffeab96dcedd54fdfc945e29a691080fe839` |
| Atlas | `9ba0f33774f8a6fde876f1f6f3d4167fa0545863be8bbe5113450a816f3b4240` |

After `99764ac` the only maintained C edit was a corrected test reference
in a `player_dispatch.c` comment. The period build's `cpp -P -undef
-nostdinc -Isrc/n64/include -Isrc` output before and after has SHA-256
`1d702f026f18b43cf623150594ea5dd683fd5b1d3dd5859c3bb9a49449308d1b`.
No later change alters the build inputs consumed by the compiler.
The private receipt names the actual build revision.

The ten PS1 synthetic checks passed. After installing the documented
Zig 0.13.0 dependency, `make ps1-exe` compared all 821,248 bytes of the
PS1 boot executable successfully on `99764ac`. No new full-track,
Ghidra, full-system or gameplay equivalence result is claimed.

### Source, host and layout audits

Against main, `make quality AUDIT_BASE=...` and the parsed comparison on
`924f7a7` found zero renamed or changed definitions across all 2,253
functions. There are 115 constrained functions covering 118,788 bytes.
The source audit found no new signature or storage disagreements.
Existing review items remain, including 99 signature groups, 54 of
1,577 object groups, 22 unresolved object names and seven duplicate body
groups. The inventories found only comment-reference edits in 16 retained
C files and two headers. Both syntax and object probes received exactly the
expected unit sets at both widths. The macro scan and layout probe saw all
110 header names, with no skipped headers. All 168 type measurements and
67 assertion sites agree after normalizing file names, including the local
`Model` and `Lift` names. All 2,236 declarations recognized by the package
reader agree. Its limited parser covers fewer functions than the manifest.

| GCC 14.2.0 diagnostic | Main | Atlas |
|---|---:|---:|
| Syntax rejections, 32 / 64 bit | 18 / 979 | 18 / 942 |
| Object rejections, 32 / 64 bit | 113 / 982 | 113 / 945 |
| Different aggregate layouts, 32 / 64 bit | 2 / 69 | 2 / 69 |
| Distinct 64-bit error roots | 55 | 55 |

The smaller rejection counts reflect grouping. The counts by diagnostic
site are unchanged. The [host diagnostics](../../engineering.md#host-diagnostics)
completed on both trees. Delta VI's five production inputs include
`vector_root.c` at global `80037944`. Its host production probe passed
the four runnable GCC 64-bit configurations. All eight mutants and five
address misuse controls were detected. Clang, sanitizer and 32-bit runtime
profiles unavailable here do not count as passes.

### Regressions and review feedback

The initial full suite at `99764ac` failed two work-package tests. Six of
the 30 matched batch entries had new unit names. The test now derives the
original package key from scope and start, verifying each transition
against the ledger and digest. Import order also changed Rabbitizer's
disassembly settings. The exporter now selects the package settings for
each call and restores the previous state. The census-refresh exception
still recognizes only the single scoped partition test under its new name.

A warm-index test reproduced the stale lookup on a second write. Its
regression writes and reads a resident unit and an overlay unit in one
process and checks for flat duplicates. The three-case work-package
self-test and the 24 focused package and placement tests passed. The
complete local suite also passed on `92174d3`. [All 377 media-free tests](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/50912218296)
passed at `92174d3`, with no failures, errors or skips. The tracker
workflow also passed. The [probe catalog](../../../tools/traces/README.md)
covers 111 modules. The earlier import check and projection panels passed.

### Tracker and documentation

The dashboard, semantic validation, tracker generator, 18 tracker tests
and static preview passed with the new receipts. The Chromium smoke test
passed at 1,440, 390, 768 and 320 pixels, including subpath navigation,
interactions and local resources. The Markdown audit checked 2,810 local
destinations including heading links. It corrected the archived actor
insertion anchor after the source path in its heading changed. The tracker
continues to publish from merged main only.

## Reproduce and extend

Use [the setup instructions](../../../README.md#build) in two clean
worktrees. Set `BASE` to an absolute checkout of `3483f6a` and `SAVED`
to an absolute path outside both trees. Set private `ROM` and `ULTRA`
as in [targets](../../targets.md). For the EXE check install Zig 0.13.0
as documented in the [PS1 build](../../../ps1/README.md) and set `PS1_ZIP`
to the unpacked-files ZIP. Run serially from the Atlas root.

```sh
(cd "$BASE" && make n64-check && make source-audit)
cp "$BASE/build/functions-O2.json" "$SAVED"
make n64-check PREVIOUS="$SAVED"
python3 tools/source_tree.py
make quality AUDIT_BASE="$BASE/build/source-audit.json"
python3 tools/semantic_diff.py "$BASE"
python3 experiments/atlas/inventory.py "$BASE"
make host-diagnostics
make workpkg-selftest
make test ps1-test
make ps1-exe PS1="$PS1_ZIP"
python3 tools/semantics.py
python3 tools/progress_dashboard.py --check
python3 tools/tracker_data.py --check
python3 tools/tracker_data.py
```

Keep generated files private. The inventory script runs each trusted
checkout's own host tools and refreshes its scratch reports. It observes
the actual paths at the probe boundaries before comparing complete
sets. For future work, keep grouped units stable during symbol renames,
preserve one-way historical replay and design chained migration support
before a second change of key. Investigate the two declaration conflicts
through real callers before attempting further grouping. Keep six
multi-scope units isolated until a split can reproduce every peer.
Resume the [collision investigation](../../omega-handoff.md) from the
latest merged baseline after independent review.
