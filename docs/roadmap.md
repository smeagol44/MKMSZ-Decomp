# Next assignments

## Strategic roadmap from 22 December 2026

The owner's [revised priorities](current-approach.md#revision-22-december-2026)
order the work below. Each line is a workstream, not a schedule. Matching
priorities further down stay open and keep their rules.

| Order | Workstream | Next step | Evidence it builds on |
|---|---|---|---|
| 1 | **N64 research and presentation reference** | The mapped-byte audit lists no candidate since [Omega XVII](campaigns/omega/17/omega17.md). Improve what the [handoff](omega-handoff.md) lists: register constraints, inferred forms and partial records. Keep all three builds identical. | [Omega XVII](campaigns/omega/17/omega17.md), Sigma, Sigma II and III, Prism II |
| 2 | **Aurora: native engineering** | [Beyond Temple](campaigns/aurora/aurora5.md) reaches Prison on the five-stage tape, and [Aurora VI](campaigns/aurora/aurora6.md) gives the program its own picture, widescreen, story and settings. [Aurora VII](campaigns/aurora/aurora7.md) draws text in full resolution. Extend live coverage, finish the last three routes. [Prometheus III](campaigns/prometheus/prometheus3.md) runs the whole recorded campaign natively, with the interpreter as the reference. Reach its [unproven places](campaigns/prometheus/prometheus3.md#follow-up-plan). | Aurora I, [Delta VIII](campaigns/delta/delta8.md), [Delta IX](campaigns/delta/delta9.md), [Delta X](campaigns/delta/delta10.md), Sigma III |
| 3 | **High-framerate rendering** | Measure physical response and frame pacing on Linux, Windows and Deck | Prism II §5, Delta VII §1.5 |
| 4 | **Portable Randomizer and characters** | [Entropy I](campaigns/entropy/entropy1.md) has the Randomizer in the application, and [SOUL I](campaigns/soul/soul1.md) loads its fighters from [packages](soul.md) without compiled moves. [SOUL II](campaigns/soul/soul2.md) has [28 characters](soul-characters.md) of the Trilogy, and [SOUL III](campaigns/soul/soul3.md) a second fighter beside the player. [SOUL IV](campaigns/soul/soul4.md) compares their moves with the running original, and [SOUL V](campaigns/soul/soul5.md) their blows and combos too. [Play](campaigns/soul/soul5-playtest.md) whole runs with them, then [moves for the second one](soul-instances.md#roadmap) and an editor | Delta VI §5, Delta VII §3, [Sigma II interfaces](campaigns/sigma/sigma2.md#recommended-character-framework-interfaces) |
| 5 | **PS1, selective** | Use the [candidate platform seams](campaigns/prism/prism3.md#5-help-for-native-work) and PS1 bodies when they answer an N64, native or Randomizer question | Prism I, II, III |

[Nexus I](campaigns/nexus/nexus1.md) connects runs of the Randomizer with other
people's games through [Archipelago](archipelago.md). Its next step is a
[test with several players](campaigns/nexus/nexus1-playtest.md) on real devices.

[Atlas V](campaigns/atlas/atlas5.md) adds local installation for both titles,
player YAML under Extras and quieter movement. Next, test upgrades from a
real v0.7.1 profile on Windows and Deck, including the system keyboard,
file chooser, speaker output, a character with local edits and a hosted
multiworld whose players prepared their files inside the application.
Preserve the cold restart and Launcher template checks as the APWorld evolves.

[Sentinel I](campaigns/sentinel/sentinel1.md) fixes imported high launches
against the two partial monk banks and adds local, exportable diagnostics.
[Sentinel II](campaigns/sentinel/sentinel2.md) adds local 15-second clips
and the Extras gallery. Next, test long sessions and audio on physical
Windows and Deck hardware, capture a field report and exercise an active
multiworld. Investigate bounded preparation time using verified logical
restart points. Preserve simulation compatibility as Prometheus changes
the memory model.

### After the five-stage reference clear

The owner reports a full 100% playthrough of Aurora V by Sagat, so all
eight stages can be finished in live play. No route of it is recorded here.
[Atlas II](campaigns/atlas/atlas2.md) turned the program into the packaged
application Absolute Zero, and [Atlas III](campaigns/atlas/atlas3.md)
separated [Byward Engine](../byward/README.md) from it.
[Aurora VI](campaigns/aurora/aurora6.md) fixed what players of Aurora V
reported and lists [what is left](campaigns/aurora/aurora6.md#limits).
[Aurora VII](campaigns/aurora/aurora7.md) made text sharp and brought the menus
closer to the original.

1. Run the [device checklist](../absolute-zero/RUN.md) on Linux, Windows and Deck.
   Start from the packages, and try the menus with a physical gamepad.
   Check real sound, floor overlap, inventory, checkpoint loads, save and
   resume and camera cuts at high refresh. Exercise Windows Vulkan and the
   open D3D12 duel case separately. Keep the owner-tested solo regression.
2. Record a complete route with original shared sound randomness. Extend
   [Sigma VI](campaigns/sigma/sigma6.md) through Prison, Bridge, Fortress
   and the ending. Compare deaths, powers, difficulties, alternate bosses,
   full saves and restores. Keep [Sigma V](campaigns/sigma/sigma5.md) and
   the independent combat checks. Use the [paired profile](../tracker/README.md#temple-execution)
   to prioritize scene traversal, actor list updates and controller
   dispatch. Prove saved-register inputs before moving more calls to C.
3. Compare clipping, lighting and effects against private reference
   frames. Follow [Delta XII](campaigns/delta/delta12.md) for a real-scene
   RT64 comparison. Try the widescreen picture and vibration on devices. Measure device latency and compare PCM against
   [Echo I](campaigns/echo/echo1.md) and [Delta XIII](campaigns/delta/delta13.md).
   Keep stable 30 Hz, independent presentation and the existing licenses.
   Optional slowdown, RmlUi and PS1 integration remain deferred.

### Native readiness after Delta VIII

The [Delta VIII proposals](campaigns/delta/delta8.md#8-proposed-aurora-ii-acceptance-criteria)
remain a separate portability backlog. Aurora II and III prioritize
interactive execution. Their projected entries grant no unmodified-unit
credit. Keep the [merged-tree readiness ledger](../tracker/records/native-readiness.tsv)
separate from runtime evidence. The Sigma III row reports 1,222 compiling
units under the host profile at each width, 831 function-level link-closed
matches and 21 independently verified units at 64 bits.

Continue the 28 platform and context services, ten LTO declaration
mismatches, scoped data resolution, clean function links and independent
unit oracles under their respective owners. Preserve separate matching
review for the 9 C99 blockers and 25 missing functions in the shared core
identified by the Delta VIII profile. For a merged-tree ladder change
follow [tracker guidance](tracker.md). The proposed command is
`python3 tools/native_readiness.py --at` when a campaign changes what
compiles, links or is verified.

### Dependency core after Delta IX

[Delta IX](campaigns/delta/delta9.md) measures the core per function: 110
functions that need 7 game functions and 37 platform routines. Of Delta VIII's
62 core needs, 18 are game code still to recover; the rest are platform
routines (five of them libultra and libc routines the manifests did not name),
a runtime helper and the 9 C99 units, which compile under host profile v2.
With a host platform layer and the runtime helpers, 1,327 exact functions
link-closed (the portability ceiling), against 831 today. These counts
refine the Delta VIII figures above: of its 25 missing functions, 18 are game
code, and its 9 C99 blockers need no matching change for a host build.
80025ED4, which Aurora II's constant floor service stands in for, was one of
the 18 (3,228 B) and is matching C since [Sigma IV](campaigns/sigma/sigma4.md). The ranked recommendations, for the owner's decision:

1. Build the platform layer by service; it alone adds 486 functions.
2. Done in [Omega XV](campaigns/omega/15/omega15.md): `animation_advance`
   (800304C0) and the other six core functions are matching C.
3. Done in [Omega XVIII](campaigns/omega/18/omega18.md): every library routine has an SDK identity in the manifests.
4. Fix the 76 declaration hazards at -m64 with one canonical declaration per
   symbol, the five narrow returns first.
5. Keep -m32 as the layout oracle: 866 units read a member that moves at -m64.

After Omega XV the core needs no more game code. With the same platform layer
and runtime helpers 2,255 functions close, against 1,327 above. The platform
layer is now the limit: without it the count stays at 835.

### Platform foundations after Delta X

[Delta X](campaigns/delta/delta10.md) turns the Delta IX findings into host
tools. Each host ABI it measured with o32 record sizes, offsets and alignment
(Linux x86 with `-malign-double`, x32, 32-bit ARM, Windows x86 through MinGW,
WebAssembly) compiles all 1,251 units of the Omega XV tree with every layout
assertion in force; every 64-bit ABI rejects 955. A compatibility layer for 41
platform keys passes its oracles on five ABIs, and with it 1,066 exact
functions link-closed, against 835 with none and 2,255 at the ceiling. The
target's 64-bit division is inexact for one class of inputs, which a host must
reproduce. Host profile v3 removes every narrow and ignored return without
changing what callers pass. The ranked recommendations are proposals for the
owner's decision and do not replace Aurora's current native configuration:

1. Make a 32-bit layout build the first native configuration; keep x86-64
   code to the generated record accessors.
2. Adopt the layer's contracts in the native runtime, service by service,
   starting with the context switch (+380 functions), which Aurora III's
   stack handoff could provide.
3. Bind the two division helpers to the target's algorithm, not C's operator.
4. Send the 13 declaration disagreements that WebAssembly rejects to matching
   review, and add size assertions for the three sequence records.

### After the first shell

Use the Aurora I beacon for physical input latency, then test locomotion
and attack responses in Temple. The beacon isolates device and display
timing from game waits. Report both paths separately. See the
[device record](../absolute-zero/RUN.md#device-record).

### Component validation, continuing

1. Keep executing the x64 Delta VI, VII and audio probes on Linux and
   Windows with contraction disabled. Extend to big-endian hosts when
   available. Preserve the six sensitive binary32 results.
2. Review [host layout isolation](architecture.md#native-layout-policy)
   before any production header change. Keep the Aurora IV stream reset
   and deadline checks alongside the original audio clock evidence.
   Measure the remaining latency on physical output devices.
3. Review stable item IDs, the platform mapper and atomic grant/save
   semantics. Exercise cancellation at each wait in the synthetic fighter
   before admitting an external donor. Never check in donor data.

## Maintaining the Atlas layout

Use [source ownership](architecture.md) when selecting a unit. First resolve
a new candidate through its scoped peers and compiler profile. Group further
only when that removes a real maintenance problem. Keep the six multi-scope
units intact until each bank can be independently relinked. Follow the
[Delta VI](campaigns/delta/delta6.md) host fixtures and
[Prism II](campaigns/prism/prism2.md) timing evidence before proposing a
shared implementation. The matching priorities below remain open.

## After Omega XVII

Start from the [handoff](omega-handoff.md), [campaign evidence](campaigns/omega/17/omega17.md),
[Sigma's decision-engine findings](campaigns/sigma/sigma.md) and the disposition of the
[individual target accesses](campaigns/omega/12/omega12-low-access.md).
`python3 tools/gap_audit.py "$ROM"` confirms that no mapped byte is unassigned.

1. **Source quality.** 124 functions still fix registers or capture incoming
   ones ([inventory](register-constraints.md)). Remove a binding only when the
   bytes hold without it, and never a capture of incoming state. Move units out
   of `unclassified` where the ledger now names their subsystem.
2. **Live actor demand.** Extend the [delayed Earth fixture](campaigns/omega/14/omega14-actors.md)
   with the actual trigger and concurrent monks and emitters. Account for
   each allocation, release and subsequent link through attachment waits.
   Separate forced saturation from ordinary reachability.
3. **Independent observations.** Check [reverse pose wrap](campaigns/omega/13/omega13-collision.md)
   with naturally produced velocities. For [nested pause](campaigns/omega/11/omega11-bizhawk.md)
   capture the actual interrupt and input queue order. Keep the forced
   timing and slot-reuse controls separate.
4. **Semantic follow-ups.** Pair the PS1 decision engine from the
   [random routines](campaigns/sigma/sigma.md#shared-random-generator-engine-math).
   Sigma II identified move table 8009FB08 and most callees behind Sigma's
   partial rows. Omega XV recovered the three kind 0x1B attacks and
   Omega XVII the full-mana special.
5. **Character framework.** Build on the [Sigma II interfaces](campaigns/sigma/sigma2.md#recommended-character-framework-interfaces).
   Confirm the read-only claims about interrupted projectiles and mana spent
   on a refused special in a running game before relying on them.

6. **Semantic review.** Since [Sigma VII](campaigns/sigma/sigma7.md) every
   matching function has a record. A new match needs one in the same PR.
   [Sigma VIII](campaigns/sigma/sigma8.md) left 84 partial rows, 78 of them
   without a recognized reference. Next come the numeric globals of the
   renderer and the shared trigger records of the overlays.
7. **Stage overlays.** Fire is the [reference](campaigns/sigma/sigma3.md) and
   Temple is complete in [Sigma V](campaigns/sigma/sigma5.md). After
   [Sigma VI](campaigns/sigma/sigma6.md) no matched overlay function is
   unclassified. Finish the partial ones by playing the stages it only
   placed. Then
   review the four units that `tools/constraint_sweep.py` can free of every
   binding without touching a capture of incoming state.
8. **Pointer representation.** Every Fire unit compiles for ILP32 and none
   for LP64, because of the `Controller` and `Actor` layouts. Decide between
   handles and 32-bit guest addresses before porting any stage. Use the
   [Fire host comparison](campaigns/sigma/sigma3.md#running-fires-c-on-a-host)
   as the regression test.

Older assignments and counts below describe their respective snapshots.

## After Omega V

Use the [Omega VI gap audit](campaigns/omega/06/omega6.md) to select N64 work from the current census. Keep prior holds and reservations in force.

## After Task 10

Preserve 1,615 digests and all three builds. See [switch recovery](campaigns/tasks/task10-switches.md) and [Wind scheduling](campaigns/tasks/task10-wind.md). Start with Bridge 802ED888 and Water 802EDC0C, then verify the multi-vector cases. Keep the unbounded 80028FA4 dispatch separate.

## Historical assignments through Task 8

Start with [Task 8A](campaigns/tasks/task8a.md). Preserve all 989 digests and all three builds. The earlier assignments below remain as historical context.

* Review the [85 held rewrites](../experiments/task8a_review.tsv) with new independent evidence. Focus on 80026B70, 8003A2E4 and 8005D9EC, then the unreferenced IDO leaves. Keep the SDK hold at 8008FB70 until its call contract is understood.
* Extend the [144-case diagnostics](../experiments/task8a_unlinked.tsv) with register liveness across merges, ambiguous stack widths and placement of read-only jump tables. Keep these trials separate from maintained coverage.
* Coordinate large gameplay and maintained nonmatches with Task 8B. Review its updated manifests and regenerate the dashboard when combining branches.

## Historical assignments through Task 7

## 1. Finish the two nonmatches and reduce compiler constraints

Find evidence for the 32-byte frame and duplicate signed and unsigned layer loads in actor_list_insert. Compare IDO lifetime and temporary allocation for the WESS fraction update. Use the paired GCC dumps for the Amulet, text width and controller clone before changing a type or register binding. Keep the assembly fallback until every instruction agrees.

## 2. Review the remaining source

Start with the [frozen review](../experiments/task6_review.tsv) and rerun `make large-live`. The live backlog includes two new post-return matches at global 8004D0F0 and Temple 802EDF2C. Establish their incoming paths and field types. Revisit the bare returns at 80017F68 and 8008FB70 only with new evidence about callers or library ownership. Investigate independent entry points for the remaining short stubs.

## 3. Improve large-function recovery

Work on stack location recovery and switch parsing in the 144 unlinked frozen cases. Track alias-dependent reloads around controller calls and test word-vs-byte conditions before trying store reordering. Treat the Task 5 fresh split as historical. Reserve new whole families from independently established entries for a future blind benchmark.

## 4. Improve ownership and data

Trace writers to the action slots and audio hook, then extend the other indirect call sites. Investigate unresolved SDK relocations across object boundaries and explain the post-RSP gap. Verify package contents against independent readers. Respect overlapping bank VMAs, the Fortress interior labels and the shared 380-byte tail. Follow the [manual protocol](research/runtime.md) for any authorized runtime work.

## Workflow for one function

1. Verify the clean baseline and identify scope, start and exclusive end from independent evidence. Check the local Ghidra report for context. Use `python tools/draft.py "$ROM" ../m2c global 0x80075320 0x50` to inspect a current example. Treat generated types as guesses. The scratch assembly is regenerated from original words.
2. Write reviewable C in the owning `src/n64/` directory. Add a row in config/functions.tsv. Begin with status nonmatch, a unique C label, and a compiler. Add only necessary linkage labels to config/symbols.ld or config/overlay_STAGE.ld. All functions in a GCC unit use the same flags. Use one function per exploratory IDO unit. Contiguous exact IDO functions can share a source file when their linked symbol boundaries agree at O2. The ELF uses the first symbol name. New data-emitting translation units need explicit placement support.
3. Run `make matrix`. Check emitted length, first differing word offset, ELF relocations and control flow. Inspect build/c/NAME.elf immediately after the chosen optimization build. The matrix ends at O3. Run `make mixed` to return to O2.
4. After exact comparison change the status to match. Confirm the linked hash against the original slice, then add the SHA-256 and scope/name to config/matches.sha256. Run `make census` and inspect changes to build/census.json against config/census.json. Update the snapshot only after explaining the differences. Run `make test verify`, `python tools/units.py` and `python tools/progress.py --census` and update the measurements. Reserve `make audit` and `make traces` for authorized emulation. CI compares compiled hashes with these reviewed records. Only a local build with the original ROM can establish full identity.
5. Commit code, tooling and evidence only. Review the staged file list before opening the PR. Keep generated assets and private metadata external.

## Midway follow-up

Preserve the [697 matches](research/midway.md). Start with the seven constant restarts in global 80008EC4. Recover the conditional saved-entry writes before factoring each restart. Compare linked words and frame size. Expand recognition of register-held targets only with predecessor and delay-slot checks. Keep the historical Task 6 reports frozen.

## After Task 7

Read [Task 7](campaigns/tasks/task7.md) and keep all 887 digests. Next steps:

* Retry the 43 drafts that did not rewrite with promote.py, then the 59 IDO drafts.
* Confirm boundaries for the 86 weak or open-review rewrites.
* Fix the last scheduling slot in 8007C620 and 8006A594.
* SDK coverage is complete since [Omega XVIII](campaigns/omega/18/omega18.md). Extend ownership coverage.

## Proposed Task 8B follow-up

This is a proposal for continuing Task 8B. It does not change project-wide scheduling or assignments. Read [Task 8B](campaigns/tasks/task8b/README.md) and keep all 1,053 digests. Follow-up rounds of this task would use at most two concurrent workers. Proposed next steps:

* Finish fortress 802ED6FC (110 edits). Wind 802F2DA8 is now [exact](campaigns/tasks/task10-wind.md).
* The remaining wind roots of 1 to 4 KiB (802EE9FC, 802EFEC8) and the 1,012-byte handler 802EF774 use jump tables. They wait for rodata placement.
* Take the largest untouched roots next: 8002BADC, 80028F3C, 80012E04, 8005BFB0, 80036964 and 8001205C, then the fire, bridge and water overlays.
* Add rodata placement for jump tables. The 23 large roots that use one become candidates. Rodata placement alone does not guarantee they match.
* 8006A594 and actor_list_insert stay open (see W7). Revisit them only with new evidence.
