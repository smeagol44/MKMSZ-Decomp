# Omega III regression record

[Engineering review](../../../engineering.md) · [Target guide](../../../targets.md) · [Platform proposal](../../../architecture.md)

## Baseline and scope

GitHub main at #98 was `913fcc8a910455d9865f541ffcc31e17c09c2469`.
The local integration snapshot used for the clean baseline was
`1d4b7b63e349a330b6c93e7ae1aaa4a1a171b26b`. The GitHub commit's tree
and the local `git rev-parse HEAD^{tree}` were both
`f6cee28eee7f72950cabea7fd730735e51f2ddb9`. This establishes identical
versioned inputs independently of the integration history. The submitted
target change is based directly on the GitHub merge.

No production C, assembly, configuration, digest, graph, census, compiler
or promotion rule changed. Both nonmatches still use assembly for 648
bytes. The #80 selector and allocator holds remain in assembly and the
#89 experiment stays outside the count. SDK substitutions and jump
vectors add no matching credit.

| Check | Intake | With target dispatch |
|---|---:|---:|
| Exact functions / maintained | 1,960 / 1,962 | 1,960 / 1,962 |
| Exact bytes / mapped CPU bytes | 567,004 / 811,908 | 567,004 / 811,908 |
| Coverage | 69.8360% | 69.8360% |
| Images identical to stock | 3 / 3 | 3 / 3 |
| Report rows changed | — | 0 |

The three images are assembly, mixed and external SDK. Each SHA-256 was
`9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6`.
The saved integration report, clean baseline and target mixed and external
reports all had SHA-256
`9c7ffbee566b8593a80bc1b30bc5e61f6341c40b648df5df122d0ba165f35974`.
The separate Omega II comparison to the original 98372be report still
passes its 15-point check with 215 additional exact functions and
123,060 bytes. Omega III added zero matching bytes.

## N64 reproduction

Use Linux x86-64, the [normal setup](../../../../README.md#build), the verified
USA Rev. 0 image and ultralib `e24c836796df4bf520ff8b11a5c9d2cea3a66cbd`.
Export ROM and ULTRA as absolute paths. In a clean #98 checkout follow
[the existing protocol](../02/omega2.md#checks) through the dashboard check.
Keep the verified report outside both checkouts. Set PRIOR to that file.
Use separate clean working directories for concurrent processes.

~~~sh
# With the new targets
make n64-check PREVIOUS="$PRIOR"
cmp "$PRIOR" build/n64-mixed-report.json
cmp "$PRIOR" build/functions-O2.json
python3 tools/progress.py --census
make test
make quality
~~~

The intake suite passed 146 tests. The combined suite passed 156,
including 157 contiguous link groups checked inside the tests. The
ten additions cover goal isolation, refusal cases, register inventory,
signature changes, source locations and a synthetic host layout.
The full build and combined tests ran before the final change of
historical PS1 output filename. The four dispatcher tests, both
panel paths and full-track comparison passed again after that edit.
The second change adds standalone tooling, tests and guidance. It leaves
the verified N64 and PS1 recipes intact. The dashboard, checked-in
census, all prior rows and all 1,960 digests passed. The
[quality checks](../../../engineering.md#reproduce-the-audit) reproduced the
inventory and reported no new signature shapes against the prior scan.
Host compiler findings are recorded separately from target regressions.

### Additional regression evidence

The unchanged checks were run on the baseline inputs. The components
of `make traces` were exercised with the build, census and contiguous
link checks above. Use the following for a replay with both private
inputs. Run the SDK and map steps separately if retaining scratch output.

~~~sh
make traces
python3 tools/clone_stores.py "$ROM"
python3 tools/engine_contracts.py "$ROM" --skip-census
make record-pairs packages actor-pair workpkg-selftest
make coverage
make sdk-exact
~~~

The census was checked separately before using the skip option. The SDK
scan still reports one conflict each for revisions H and I. The external
image uses the existing verified selection.

| Check | Result |
|---|---|
| Compiled N64 functions and rewards | 318 C comparisons and 20 scripted reward cases passed |
| Paired inventory and animation | 3,332 and 65,536 cases passed |
| Pickup system | 321 manager, 274 stage batch and 192 native texture/palette comparisons passed |
| Actor and text boundaries | 320 actor and 768 text cases passed |
| Lifecycle | Four original and four trial scheduler scenarios, 32 N64 and 28 PS1 reset checks passed |
| Pool and sound evidence | Eight clone sites in three memory configurations each and the engine contract checks passed. No conclusion about hardware exception recovery. |
| Other tools | Record pairs, packages, actor pairs, work package self-test, coverage map and SDK scan completed |

## PS1 rebuild and analysis

Use [the PS1 prerequisites](../../../../ps1/README.md) including the pinned
external references. Supply PS1, BIN, CUE, MYTH and SIG for the full run.
The executable-only check needs only the unpacked ZIP and its tools.
The four input metadata files used from MythologyKombat were checked
against their pinned Git blobs for the final replay. The 16 local
PsyQ signature directories matched the pinned Git subtrees.

~~~sh
make ps1
make ps1-track ps1-test ps1-panel
python3 ps1/panel.py "$ROM" "$PS1" "$MYTH"
cmp ps1/panel.tsv build/ps1/panel-task1.tsv
python3 ps1/sdk.py build/ps1/boot.rebuilt "$SIG"
python3 ps1/compiler.py --runner qemu-i386
python3 ps1/task11.py "$ROM" "$PS1"
~~~

* All 821,248 EXE bytes matched. SHA-256 was
  `45a937ac7785af328ae90cba37924b7b7c423ef01c28c116f193e1c1c0d0f1cd`.
  Re-encoding the supplied track with the rebuilt EXE reproduced all
  228,991 sectors and all 183 compared unpacked files. This preserves
  the original filesystem and does not demonstrate new disc authoring.
* Historical replay reproduced all 100 rows, SHA-256
  `a5e8108cd9d7bbcf97c74ff11ab5f7927b258e7160d46601eff0baa29db7678d`.
  Live selection retained the 15 oracles but replaced 15 candidate
  pairs. Both results coexist. Three analysis and seven correspondence
  tests passed. The PsyQ 400 scan repeated 100 starts and 76,820 bytes.
  The host could not execute the original i386 compiler directly. With
  QEMU the compiler experiment reproduced four actor matches at -O2.
  All 24 paired save slices and the forced empty-list case passed.
* With [the existing analysis environment](../../../../ps1/ghidra/README.md),
  Ghidra 12.1.2, JDK 21 and PyGhidra 3.1.0, the synthetic two-bank smoke
  test passed. On clean #98 inputs we analyzed resident and all eight
  overlays, seeded the resident oracle entries and repeated the
  [Task 3 procedure](../../../../ps1/task3/README.md) with validation count 10.
  The dispatch goals `make ps1-prepare` and
  `make ps1-analyze PS1_SCOPE=bridge` also prepared nine scopes and
  analyzed Bridge in a separate project. Metadata lookup succeeded.
* The refreshed set has 437 scoped pairs, 102 expansion rows and 13
  backlog entries. Twelve decompilations including two held cases
  completed and direct call targets agreed. The six output tables
  reproduced byte for byte on repeat validation with the pinned metadata.
  These are research results. They confer no N64 matching status.

## Limits

The runs cover the regression workflows above, without replaying historical
permutation campaigns or the optional PSXRecomp analyzer. There was no
console boot, hardware timing study, Windows or Clang run, GPU or audio
benchmark, or native game build. The PC placeholder correctly failed.
All game inputs and generated reports stayed local.
