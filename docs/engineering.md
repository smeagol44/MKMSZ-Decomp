# Absolute Zero engineering review

[Targets](targets.md) · [Register inventory](register-constraints.md) · [Architecture and PC feasibility](architecture.md) · [Validation](campaigns/omega/03/omega3-validation.md)

**Recommendation for review.** Keep the matching tree stable. The first
source work should resolve a small family of conflicting declarations.
The first platform work should reproduce data layouts and state transitions
in independent tests. A whole-program native compile would currently hide
important questions behind thousands of repeated header diagnostics.

## Reproduce the audit

The snapshot is the unchanged N64 source and configuration of merge
913fcc8 (#98). From the project root, use the [research environment](../README.md#build)
with Python 3.12, pycparser 3.00 and x86-64 GNU cpp/GCC. No console media,
period compiler binaries, system C headers or multilib link libraries are
needed for these commands.

~~~sh
make quality
# On the baseline revision with these tools installed
cp build/source-audit.json ../before.json
# After a proposed edit
make source-audit AUDIT_BASE=../before.json
~~~

Each subcommand runs separately. Inspect the machine-readable reports in
ignored build output. Compare the same compiler and flags across revisions.
There is no aggregate score. Counts below have different units and overlap.

| Measurement | Result | How to interpret it |
|---|---:|---|
| Maintained definitions / C files / headers | 1,962 / 1,079 / 49 | Every manifest function resolved in its unit. Includes two nonmatches. |
| GCC / IDO assignments | 1,763 / 199 | Period profiles, independent of the host diagnostic compiler. |
| Units with one maintained function | 945 | Intentional isolation is common. Combining these can alter scheduling, BSS and data placement. |
| Largest units by manifest entries | 57 / 55 / 37 | decision_calls, segment_8005, decisions. The first and third are coherent families. The address bucket warrants a caller index. |
| Address-derived function names | 1,828 | Exact pattern func_ plus eight hex digits. Does not count other address labels. |
| File-scope extern object names ending in eight hex digits | 1,313 / 1,406 | Distinct spellings, including header declarations. Several names can alias a word. |
| External function groups with multiple coarse signatures | 129 / 2,244 | 48 have multiple return shapes, 15 include an unspecified argument list. These sets can overlap. |
| Equal rendered bodies of at least 128 characters | 7 groups / 14 functions | Exact pycparser body text, including local names, excluding the signature. No claim of semantic identity. |
| Nonliteral shift counts / bit-field declarations / possible KSEG constants | 91 / 18 / 64 | Distinct preprocessed source coordinates per category. Candidates for inspection only. |
| Compiler constraints | 47 functions / 43,604 bytes | 26 allocation, 5 lifetime, 16 state. All inventoried explicitly. |

[Source audit](../tools/source_audit.py) uses one preprocessed tree per
unit, strips current GNU register syntax for parsing, and retains cpp
coordinates in build/source-audit.json. Macro expansions can give columns
beyond the original line. The signature screen resolves typedefs, uses
32-bit target long, adjusts array and function parameters to pointers and
collapses pointer targets, qualifiers and aggregates. It skips static
functions and groups file-scope declarations by resident name or the
declaring unit's bank. Unowned imports are tentative. It cannot resolve
indirect calls, prove the ABI or detect disagreements hidden by identical
coarse shapes. An unspecified parameter list can be compatible. A baseline
comparison rejects a new disagreement or a new shape in an existing one.
Additional callers that reuse a known conflicting shape can pass. The
check does not freeze line numbers or reject repairs. Review call sites
before replacing a baseline.

### Omega VI · External storage review

On the unchanged N64 inputs of c4710c7, the same `make source-audit` pass
resolved **1,358 scoped storage addresses**. Of 70 groups with multiple
coarse shapes, 55 used one spelling and 15 involved aliases. Ten included
both a pointer and a 32-bit scalar. Another 27 had exactly two scalar
shapes differing only in signedness. Review these as leads. Overlapping
views and end labels can intentionally share an address.

```sh
PYTHONPATH=tools python3 -m unittest discover -s tests -p test_object_audit.py
make source-audit
python3 - <<'PYTHON'
import json
with open("build/source-audit.json") as source:
    report = json.load(source)
print(report["object_review"]["global/800A81F4"])
PYTHON
```

For example, [the setter unit](../src/n64/resident/audio/wess/wess_set_pan_mode.c) declares
`field_800A81F4` as signed char and [the voice header](../src/n64/include/audio_voice.h)
declares it as unsigned char. [One consumer](../src/n64/resident/audio/wess/wess_change_pan.c)
tests for zero. That test cannot decide the signedness, nor can the
setter argument alone. Check the load widths and uses across callers
before changing a shared declaration.

* `external_object_groups` counts file-scope extern addresses from
  absolute assignments in `config/symbols.ld` and the unit's overlay
  script, with the latter applied last. Below 802ECE30, imports share
  resident identity. At and above that boundary the consuming scope
  stays in the key, even for labels declared in the global script.
  This conservative split can miss shared high-memory objects.
* `object_review` keeps each disagreeing shape, spelling and source
  coordinate. Repeated includes count once per key. Array nesting and
  element shapes survive typedefs. Bounds, pointer targets, qualifiers,
  aggregate layouts, actual use and relocations are outside this check.
  Only identical starting addresses are compared.
* `unresolved_objects` lists 22 names with at least one declaration
  lacking a unique address and scope across the unit's banks. These
  declarations are excluded from comparisons. The tool does not guess
  an address from a suffix.
* `AUDIT_BASE` also rejects new shape disagreements by scoped address
  when the saved report includes `object_review`. A pre-Omega VI
  baseline still checks function signatures and prints a notice.
  New aliases repeating an existing shape can pass.

### Source findings

* **Calling conventions.** [The controller definition](../src/n64/resident/mixed/controller_io.c)
  defines 80001BA0 with no parameters. [A caller](../src/n64/resident/platform/pad_input.c)
  declares a pointer argument and supplies D_801AE688. The extra register
  may be ignored on the target. The C declarations still disagree. For
  8000322C, compare [scroll_panels](../src/n64/resident/ui/scroll_panels.c) with
  [actor_update](../src/n64/resident/render/actor_update.c). The pointer and word roles reverse.
  A 64-bit compiler cannot treat this as harmless. Inspect live arguments,
  return consumers, address-taken uses and stock relocations before editing.
* **Control and arithmetic.** [Track setup](../src/n64/resident/audio/wess/wess_initialize_track.c)
  shifts 1U by a byte at line 35 on mask 0x10. Two of the calls into
  8007EC4C pass zero for the parameter record. [80080A88](../src/n64/resident/audio/wess/wess_play_tagged_event.c)
  and [8007EF50](../src/n64/resident/audio/wess/wess_play_event.c) forward a word. Its subsequent
  [conversion to a pointer](../src/n64/resident/audio/wess/wess_claim_slot.c) and the selector range
  need review. Counts at least 32 are undefined in this C expression.
  The [#80 evidence](campaigns/omega/02/omega2-parameters.md#selector-shifts-retained-in-assembly)
  concerns *other* consumers. It proves neither reachability nor a bound
  for setup. Since Omega XVII all three write the count with
  `TARGET_SHIFT_COUNT`, which masks it on a host.
  [The dictionary](../src/n64/resident/resources/dictionary.c) tests the width limit after a
  signed shift. Establish its initial width and update invariant separately.
* **Target layout.** [Actor and Controller](../src/n64/include/actors.h) explicitly
  check 0x118 and 0x720 bytes. [Arena cursors](../src/n64/resident/world/arena.c) narrow
  pointers to target words. [Pad sampling](../src/n64/resident/runtime/retrace_input.c) overlaps
  two halfwords with a big-endian word. Bit-field allocation order, signed
  right shift of negative values and integer-to-pointer conversion depend on
  the implementation. Unaligned loads, incompatible effective types and
  signed overflow require path-specific checks. A successful byte comparison
  cannot settle those questions. See [C11 draft](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf)
  §§6.2.7, 6.3.2.3, 6.5, 6.5.7 and 6.7.2.1.
* **Readability and duplication.** Shared domain headers such as
  [draw_queue.h](../src/n64/include/draw_queue.h) make offsets and consumers discoverable.
  In contrast, unrelated segment files repeat local declarations. Preserve
  numeric labels as stable keys and add descriptions of verified effects,
  units and ownership near a shared declaration. For example 8005662C and
  Earth 802ECF64 have equal printed bodies but different ownership. Keep
  both entries. Share test inputs before considering common source.

### Host diagnostics

[The host probe](../tools/portability.py) runs GCC with syntax checks
only on every unmodified unit and records compiler version, flags, unit,
header location, warning option and message in build/portability.json.
It checks the requested pointer width first. Tool errors fail the command.
Reported source errors are findings. The optional HOST_GCC selects a
different GCC executable. A clean syntax pass says nothing about assembly,
linking, runtime behavior or a Windows ABI.

| GCC 14.2.0, Linux x86-64 | -m32 | -m64 |
|---|---:|---:|
| Units rejected by the front end | 20 | 850 |
| Pointer to integer size warning sites | 0 | 575 |
| Integer to pointer size warning sites | 0 | 496 |
| Strict alignment cast sites | 428 | 454 |
| Implicit function declaration sites | 19 | 19 |
| Incompatible pointer sites | 7 | 7 |
| Old-style prototype sites | 18 | 18 |

Sites are unique by file, line, column, severity and GCC option.
830 units fail only in the wider mode. All 850 rejected wide units
include at least one negative-size layout assertion, 810 from the actor
header. Retain those assertions. An alignment warning does not establish
a misaligned access. Use the narrow run to prioritize missing declarations
such as controller_wait and the incompatible call views in the enemy decision files.
A synthetic fixture independently exercises the pointer-width guard and
address truncation. Neither host mode builds the game.

## Engineering and maintenance

* [Register checking](../tools/register_constraints.py) compares actual
  bindings, empty operands, direct helper uses, reviewed rows and the
  existing coverage set. It does not follow indirect or nested helper calls
  or prove incoming register state. This is part of the media-free test suite.
  Historical GCC debug units, assembler branch swapping and the
  [IDO private-storage check](engineering/ido-bss.md) remain separate constraints.
  Never drop these flags or turn an empty output into an invented value
  to make a host diagnostic disappear.
* The root Makefile historically shared build filenames and the PS1
  panel selected from changing input. [Selectable tasks](targets.md)
  now compare the two N64 reports before reuse and separate historical
  PS1 replay from live ranking. Worktrees still isolate concurrent jobs.
  Evidence and other reports are dated snapshots. Start at the current
  dashboard and [ledger](campaigns/omega/02/omega2.md) before using historical claims.
* The existing test suite covers synthetic compiler/linker behavior,
  contiguous placement and many research invariants. Private comparisons
  also exercise bounded execution. Neither layer proves a full session.
  Keep the four maintained assembly files, experiment sources, PS1
  research, SDK substitution and primary C population separate. The
  report inventories file types across these directories. The AST and
  dual-width counts cover maintained N64 C only. Compiler tools, scripts
  and documents were reviewed by workflow and sampled for failure modes,
  without a line-by-line proof of correctness.

## Prioritized debt and work order

| Priority | Component and failure | Dependency | Resolution and acceptance |
|---|---|---|---|
| P0 before reuse | Setup selector at 8007E90C and shifts held in #80 | Producer masks and all reachable counts | [Omega XVII](campaigns/omega/17/omega17-audio.md#the-shift-count) gives them one exact form that is defined on a host, accepted for four sites in the pinned N64 toolchain only. No bound is proven. Trace both forwarded records before relying on one. |
| P0 before reuse | Pool exhaustion and partly initialized sound sends | [Task 13](campaigns/tasks/task13.md), [clone probes](campaigns/omega/02/omega2-clone-stores.md) and review of actual exception paths | Keep the #89 pilot outside coverage. Require site-specific evidence, success/failure checks and exact linked code. No guard inserted into matching code. |
| P1 | Cross-unit call contracts and implicit declarations | Complete caller and callback evidence | Pilot 80001BA0, then 8000322C. Resolve one family per review. Require unchanged prior reports, no new signature differences and all builds. |
| P1 | Scheduler states and incoming registers | [Inventory](register-constraints.md) and context save/restore | Document initial state on each path before considering a host implementation. Exercise yield and resume with synthetic sentinel values. |
| P1 | Guest addresses, overlay reuse, size and byte order | Layout and lifetime contracts | Demonstrate checked decode and round trips on synthetic buffers, including stale handles, before moving any resource reader. |
| P2 | Repeated record views and isolated units | Settled contracts and compiler evidence | Consolidate headers in small groups. Track duplicate bodies, compare every caller and retain address ownership. |
| P2 | Historical workflow and toolchain drift | Pinned inputs and separate scratch roots | Keep a clean prior report, replay the panel and run host diagnostics with a pinned compiler on release candidates. |

P0 here blocks **portable reuse** pending investigation. This review changes
no eligibility, production definition or coverage status. Future matching
can proceed in unrelated, independently bounded scopes.
