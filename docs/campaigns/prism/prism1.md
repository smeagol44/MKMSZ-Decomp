# Prism I · PlayStation research foundations

**Both executables implement the same wait, phase and rate rules, and
most of their animation and stage data agrees word for word. Most of the
PS1 differences found are in the images and the stage mesh.** The
cooperative scheduler, the frame-loop pacing, the wait arithmetic and the
animation players produce identical results on N64 and PS1 in every
bounded scenario. That establishes matching rules under the tested inputs.
It does not establish live cadence or gameplay equivalence at a given
dispatch rate. Those remain unverified: Bridge collision differs, enemy AI
was not paired and the interpreters were hooked, not executed. 26 of 28
paired character banks agree in every aligned 4-byte group under a
byte-order swap. The other two banks keep their scripts and redraw the
images. All 84 ordinary pickup records agree in every non-pointer word.
11 of 12 collision files agree group for group. Stage scenes keep every
object and placement on 7 of 8 stages, and PS1 has fewer faces on all 8.
Group agreement is not a field-by-field decode (§7).

This campaign did research only. It changed no N64 source, build script,
placement or match status. It is not a PS1 decompilation, a port or a
coverage measurement. There is no aggregate PS1 percentage.

Evidence labels in this report:

* **Static**: a comparison of bytes or instruction words in the digest-checked
  images.
* **Bounded execution**: stock instructions run in Unicorn on synthetic RAM.
  There is no BIOS, OS, video, audio or device behavior.
* **Synthetic**: original fixtures written for the tests. They contain no game
  media.
* **External**: a claim made by the Wiki or MythologyKombat that this campaign
  did not recheck.
* **Hypothesis**: an inference that has not been verified.

Nothing here is runtime-confirmed. No emulator or console was used.

**Later work:** [Prism II](prism2.md) decodes the PS1 textures and palettes,
compares the camera, pairs the enemy decision tables, and resolves the Bridge
differences to records.

## Reproduce

Use the research environment (`requirements-research.txt`). Inputs are the
clean N64 USA Rev. 0 ROM and the unpacked SLUS-00476 ZIP. Both are
digest-checked and read only, and nothing decoded is written.

```sh
python3 tools/prism_timing.py --rom "$ROM" --ps1 "$PS1"   # ~0.5 s
python3 tools/prism_assets.py --rom "$ROM" --ps1 "$PS1"   # ~12 s; --part to select
PYTHONPATH=tools python3 -m unittest tests.test_prism -v  # media-free
```

The tools print counts and equality classes only, never media bytes.
[test_prism.py](../../../tests/research/test_prism.py) checks the following without media:

* the scheduler model, including s16 wrap and restricted modes;
* phase rounding and the rate timer;
* the latency table;
* the script decoder;
* frame geometry;
* a synthetic type-5 image in both byte orders.

[correspondences.tsv](../../../ps1/prism1/correspondences.tsv) lists the 80
pairings this campaign used. Each row gives its scope, method and limits.

## 1. Consolidated PS1 research status

| Area | Status | Evidence and source |
|---|---|---|
| EXE identity and rebuild | **Established** | [Task 1](../../../ps1/README.md): 821,248 bytes reassemble, and 0 of 228,991 sectors differ after re-encoding. |
| Load layout and the 8 stage overlays at 80130FF8 | **Established** | Task 1, Wiki PS1-Research, MythologyKombat `docs/EXE_OVERLAYS.md`. |
| PsyQ library identification | **Established** for 100 starts | [sdk.py](../../../ps1/sdk.py) with set 400, PsyQ 4.0 best fit. Prism I used it to name VSync, VSyncCallback, DrawSync and GetRCnt. |
| Compiler family | **Partial** | Four GCC 2.7.2 leaves reproduced (Task 1). Compiler and flags are not uniquely identified. |
| Ghidra and PyGhidra workspace | **Established infrastructure** | [ps1/ghidra](../../../ps1/ghidra/README.md), with 63 Wiki landmarks. Not rerun in Prism I, and nothing in this report depends on it. |
| Function correspondences | **Partial** | 100-pair panel (15 oracle pairs, 85 candidates), Task 3 expansion (93 rows), Sigma's 6 RNG routines, the 12 timing routines and 16 pickup callbacks below. There is no complete map. |
| Resource directory | **Established** (Wiki) | 207 entries: 28 movies plus 179 files. PS1 IDs differ from N64 IDs. |
| Pickups, inventory, saves, enemy streams, selector | **Established statically** (Wiki) | Wiki PS1-Research and N64-PS1-Comparison. The pickup records are now value-matched (§4). |
| Resource formats | **Partial** | Character banks, scenes, collision and WESS sequences are compared in §2. TXD, TSQ, LCD/LSD sample banks, BIN backdrops and STR movies are not decoded. |
| Simulation timing rules | **New: wait, phase and rate rules established in bounded execution.** Live cadence unverified. | §3. |
| RNG | **Established for the algorithm** (Sigma). Prism I adds the seeding structure. | §4. |
| Enemy decision engine | **Unexplored on PS1** | Sigma classified it on N64 only. |
| Camera, projection, GTE use | **Unexplored on PS1** | N64 known from Omega X. |
| Runtime behavior of any kind | **Unexplored** | MythologyKombat reports a Temple boot (external). |

MythologyKombat at a7bda2c6 is a static recompilation with a host runtime.
Its renderer and FMV notes describe the host side: a 60 Hz wall-clock pacer,
a GPU and MDEC/XA replacement. Its format table classes the 29 `.LCD`
files as headerless SPU-ADPCM by heuristic and the 29 `.LSD` files as
id-table containers. Its 443
guessed symbols remain hints, as Task 3 found. We reused its overlay
manifest and format inventory. We did not reuse its timing, because its
pacer replaces the game's VSync path.

## 2. Presentation and resource research readiness

### Character animation and sprites

The **28 paired banks** were read from the ZIP and from the N64 global
files, decoding LZW where needed.

* 26 banks are **endian-equivalent** in a group sense. Every aligned
  4-byte group is equal after a word swap, a halfword swap or as raw bytes.
  Two exceptions are close: QUANCHI2 matches 29,585 of 29,648 groups and
  HOVMONK 24,885 of 24,890.
* In these 26 banks, image counts and image dimensions are identical, as
  decoded.
* The scripts, frame tables and descriptors were not decoded field by field
  in these banks. Group agreement makes them very likely the same data, but
  it does not prove that each group is the same field.

**FIREGOD** (N64 21) is re-encoded.

* Its 113 table words are equal.
* 442 script tokens sit at the same offsets through +900.
* All 86 control and end tokens have equal operands.
* All 356 frame references point to shapes with equal descriptor counts.
* Only 4 shapes have equal geometry. PS1 redraws the frames larger: 60 of
  279 images keep their size, and the total area grows from 1,560,688 to
  2,053,888 pixels.

**Sub-Zero** (MKSZ, N64 87) is the only bank with a script difference.

* N64 has one extra 4-frame phase at +468. Table entry 7 points to it. On
  PS1, entries 7 and 8 share one phase, and the 47 later entries move by 0x14.
* After removing that phase, 739 tokens align in order.
  * 484 of 490 frame references have equal geometry.
  * The 6 that differ are Ice frames, 84×28 on N64 and 100×38 on PS1.
  * The 4 callback operands and the 84 placement operands are equal.
* No direct `select(0, 7)` constant was found on either platform. The
  reachability of entry 7 is open.

The images are native type 5 on both platforms.

* PS1 reads the bitstream as little-endian 32-bit words, most significant bit
  first. Pattern bytes stay MSB-first. This was checked by bit consumption
  ending exactly at the next image on both platforms.
* All 341 Sub-Zero images decode.
  * 11 differ in size.
  * Of the 330 with the same size, 58 are identical, and all 330 have
    identical transparency masks.
  * 210,984 of 1,393,152 pixel indices differ. 139,162 of those differ by one
    index.
* The PS1 model-0 pattern dictionary is about half the N64 size.
* **Hypothesis:** PS1 re-encoded the same poses with a lossy pattern budget.
  Palettes were not compared, so no visual claim follows.

Four PS1 banks have no N64 pair. They are HANGLID (no type-5 images),
HEADLESS (218 images), HOUND (123) and PGRUNT5 (72). Their use is unexplored.

**Readiness:** frame selection, timing and placement data are candidates
for sharing between the platforms for 27 of 28 enemies and fighters. A
field-level decode of each bank should confirm that before a port relies
on it. For Sub-Zero the
one phase needs a decision. Any PS1-style presentation needs PS1 images and
palettes. A native presentation layer can treat images as a per-platform
asset set behind script data that agrees between the platforms.

### Stage geometry and collision

Scene files use the Wiki format (magic AABBCCDD, 0x48-byte objects).

* On 7 of 8 stages, object counts, rotation and translation, flags and
  animation counts are equal for every object.
* PS1 has fewer faces on every stage:

  | Stage | N64 faces | PS1 faces |
  |---|---:|---:|
  | Temple | 2,602 | 2,454 |
  | Earth | 1,386 | 1,169 |
  | Water | 2,241 | 2,126 |
  | Wind | 3,123 | 2,560 |
  | Prison | 2,343 | 1,920 |
  | Fire | 1,724 | 1,649 |
  | Fortress | 1,894 | 1,330 |
  | Bridge | 2,197 | 1,861 |

* Bridge differs: 727 N64 objects and 735 PS1 objects, with 550 placements
  equal by index.

Collision files (magic 00112233): 11 of 12 agree in every aligned 4-byte
group under a byte-order swap. They were not decoded field by field. Bridge is 16,904 bytes on N64 and 16,964 on PS1. An
alignment finds 3,035 equal groups, 66 replaced, 47 deleted and 141 inserted.

**Readiness:** collision is a candidate for sharing for 11 files, pending a
field-level decode. The Bridge layout is a
real data difference and needs a scoped study before any cross-platform
claim about Bridge movement. Mesh detail is a presentation difference: PS1
removes faces but keeps objects. PS1 textures (TXD, TSQ) are undecoded.

### Camera and projection, effects

* N64 projection, model quads and the narrowing of depth to signed halfwords
  are documented in [omega10-scene.md](../omega/10/omega10-scene.md).
* PS1 camera code and GTE use were not examined.
* Effects share the character bank format (WATERFX is endian-equivalent).
  Stage effect code was not compared.

### Audio and music

* The WESS sequence banks differ in container. N64 has SN64 and SSEQ data;
  PS1 has SUBZERO.WMD (SPSX) and SUBZERO.WSD (SSEQ).
* N64 has 590 sequences and PS1 has 588. Event bodies after the 32-byte track
  header are equal for 526 at the same index and 555 as a multiset.
* Track headers differ because they name platform instrument banks. Patch
  counts are 0x64 and 0x65.
* **Hypothesis:** the music and sound event data is shared and the
  instruments are per platform.
* LCD and LSD sample banks are undecoded.

### Cinematics

The 28 movies are directory IDs 0x00 to 0x1B, with size zero (Wiki).

* They are not in the unpacked ZIP. Task 1 needs the BIN for them.
* MDEC video and 37.8 kHz XA audio are known from MythologyKombat (external).
* No movie was examined.

### Resource ownership, loading and release

* PS1 stages stage-load through a read, size lookup and copy path (Task 1
  ports checker). N64 loads directly to 802ECE30.
* PS1 and N64 directory IDs differ. For example MKSZ is 0x90 on PS1 and 0x87
  on N64. The [ledger](../../../ps1/prism1/correspondences.tsv) pairs them by
  content.
* PS1 heap consumers and release points are unexplored. The Task 1 caution
  about the heap argument inside the overlay window still applies.

### What must be resolved before a native presentation architecture

1. PS1 palettes and TXD/TSQ texture formats, so the PS1 look can be rendered.
2. PS1 camera and projection, including any GTE precision behavior.
3. The Sub-Zero phase-7 difference, and which build's script a native
   build follows.
4. The Bridge scene and collision difference.
5. Movie and sample-bank containers, if PS1 media is in scope.
6. Resource lifetime on PS1, if PS1 assets are streamed rather than
   converted ahead of time.

## 3. Animation and timing discoveries

### Matching cadence rules on both platforms

The rules below match. The live cadence each console reaches, and any
gameplay equivalence at a given rate, are unverified.

| Step | N64 | PS1 |
|---|---|---|
| Retrace source | `osViSetEvent(…, 3, 1)`: one message per retrace. PAL uses a 16,666 µs timer ([display_setup.c](../../../src/n64/resident/render/display_setup.c)). | `VSyncCallback(80032760)`, named by its PsyQ signature. |
| Retrace callback | `retrace_input` 80015950 increments the counter of retraces since the last dispatch (call it *extra*). | 80032760 increments the same counter. |
| Frame loop | Draw, then spin until extra ≥ 2 ([frame_loop.c](../../../src/n64/resident/runtime/frame_loop.c)). | VSync(0), then spin until extra ≥ 2. |
| Draw gate | Drawing and the spin are skipped when the draw flag is clear (80014238). | Same branch (8003108C). |
| Dispatcher | Subtracts extra+1 from each controller's s16 wait and wakes those at ≤ 0. | Same, plus a GetRCnt(RCntCNT1) sample around each controller (see below). |
| Restricted modes (≥ 3) | Only class 0x4xx controllers count, by 1, and they wake on the exact transition to 0. | Same. |
| 56-step counter | Advanced by extra. | Same. |

[prism_timing.py](../../../tools/prism_timing.py) pins 29 instruction words for
these steps. It also runs each dispatcher in 9 scenarios on synthetic
controller lists:

* steady 30 Hz;
* sustained 20 Hz;
* sustained 15 Hz;
* mixed slowdown;
* an undrawn loop with extra 0;
* s16 wrap and negative waits;
* two restricted-class cases;
* restricted mode 5.

That makes 72 dispatches per platform, 144 executions in all. Every wake
set and every stored wait equals one pure model. The phase player's tick
rounding agrees in 24 paired cases (48 executions): odd tick counts above
1 play one tick shorter. The rate timer agrees in 24 paired cases (48
executions): it starts at 1, reloads its period on reaching 0, and
a period of 0xFFF never advances.

Call-site censuses of the resident code agree closely:

| Callee | N64 sites | PS1 sites |
|---|---:|---:|
| controller_wait | 860 | 837 |
| Phase player | 191 | 192 |
| Script interpreter | 283 | 290 |
| Animation selector | 261 | 262 |
| Rate advance | 69 | 69 |
| random_uniform | 92 | 92 |
| Clone | 372 | 366 |
| Exit | 250 | 252 |

Constant wait arguments have nearly the same distribution. Counts are N64
then PS1:

* wait(1): 239 / 234
* wait(2): 191 / 184
* wait(4): 100 / 107
* wait(30): 24 / 24
* wait(60): 18 / 17

Phase-player tick constants are identical except for one extra 4 on PS1.

### Two time bases

* **Retrace-compensated:** wait(n) for n larger than extra+1. Its duration
  in retraces depends on how many retraces each dispatch took.
* **Dispatch-locked:** wait(1) loops, rate-based animation (the timer counts
  calls) and per-dispatch movement. These advance once per dispatch, however
  long the dispatch took.

The compensation is not scale-invariant. The table gives retraces until wake
at a fixed spacing of 1, 2, 3 or 4 retraces per dispatch. It comes from the
model, which both executables match.

| Wait | 1 | 2 (30 Hz) | 3 (20 Hz) | 4 (15 Hz) |
|---|---:|---:|---:|---:|
| 1 | 1 | 2 | 3 | 4 |
| 3 | 2 | 2 | 3 | 4 |
| 4 | 2 | 4 | 3 | 4 |
| 6 | 3 | 4 | 6 | 8 |
| 8 | 4 | 6 | 6 | 8 |
| 12 | 6 | 8 | 9 | 12 |

At 30 Hz the decrement is 3 per 2 retraces. A wait(4) therefore lasts 4
retraces at 30 Hz and only 3 at 20 Hz. Slowdown can shorten a wait.

### Platform slowdown and the owner's observation

* The wait, phase and rate rules match, and the script data agrees as
  groups (26 banks) or token by token (FIREGOD, Sub-Zero after one phase).
  This is consistent with the owner's report that the platforms feel
  practically identical. It does not show that two consoles at the same
  dispatch rate run the same gameplay. Live cadence, collision on Bridge,
  enemy decisions and the interpreters themselves were not compared in
  execution, so gameplay equivalence remains **unverified**.
* The visible frame differences found statically are image redraws and one
  N64-only Sub-Zero phase, not different frame counts per phase.
* **Hypothesis:** any perceived difference in animation frame counts comes
  from how often each console reaches a dispatch. That would be render
  slowdown, which a static study cannot measure, or Sub-Zero's phase 7.
* Undrawn loops dispatch as fast as the CPU allows, on both platforms. Any
  wall-clock timing there depends on CPU speed. That makes it
  platform-specific by construction.

**PS1-only profiling hook:** the PS1 dispatcher samples RCntCNT1 around each
controller. It keeps the maximum at gp+0xB88 and that controller's class at
gp+0xB50. Nothing in this campaign found a reader that affects gameplay. Its
consumers are open.

### Building on Omega V and XIII

* Omega V showed that the timed pose and its bounds decide contact, in
  paired execution. Prism I adds that the wait and script layer around those
  poses is the same on both platforms.
* Omega XIII's interpreter ownership and restart findings are N64 results.
  The PS1 interpreter call counts are consistent with them, but the
  interpreter was hooked, not paired, so they are not transferred.
* No new paired contact or collision timing was measured. Contact data for
  Sub-Zero's 6 Ice frames differs in size. Whether their bounds differ is
  open, because bounds come from a separate stream.

## 4. Cross-platform gameplay findings

| Subsystem | Finding | Evidence |
|---|---|---|
| Animation transitions | Same scripts except Sub-Zero phase 7. Identical phase and rate players. | Static and bounded execution |
| Movement and collision | Collision agrees as aligned groups for 11 of 12 files (not field-decoded). Bridge differs. Dispatch-locked movement scales with the dispatch rate on both. | Static |
| Actor and controller lifetime | Same scheduler arithmetic. Clone and exit census 372/366 and 250/252. Allocation pools were not compared. | Bounded execution and census |
| Enemy decisions | 26 enemy banks agree as aligned groups. random_uniform has 92 call sites on both. The engine code is not paired. | Static |
| Inventory and items | All 84 ordinary records are equal in every non-pointer word and sit contiguously in the matching PS1 stage overlay. Their 16 callbacks pair one-to-one, scoped by stage. | Static |
| Stage progression | The selector label order is the same (Wiki). Not examined further. | External |
| RNG | Same algorithm (Sigma). Prism I adds that both seed from two hardware counter samples at startup. N64 uses CP0 Count at 800147F8 and PS1 uses GetRCnt(RCntCNT1) at 80031618, with different bit selections. Both retrace callbacks add a halfword to the state x every retrace. N64 adds the first pad word. PS1 adds 800D7F6C, which the callback also logs to a ring buffer. That this is the pad state is a **hypothesis**. | Pinned words |
| Persistent state | The PS1 memory-card format is documented (Wiki). It was not compared with N64. | External |

The RNG finding extends Sigma's model. The algorithm is the same, and the
seeding *structure* is the same. Sequences still cannot be reproduced across
platforms or runs from one seed, because the seed comes from hardware timing
and the state mixes in input on every retrace.

Pickup callback pairs, in N64 → PS1 form. These overlay addresses are only
meaningful inside their stage.

| N64 label | N64 | PS1 |
|---|---|---|
| fire_script_dispatch | 800386C4 | 800545A4 |
| stage_key_crystal_award | 80038770 | 80054654 |
| pickup_potion | 800388FC | 800547CC |
| pickup_shield | 8003892C | 800547FC |
| pickup_eye | 8003895C | 8005482C |
| pickup_formula | 8003898C | 8005485C |
| pickup_herbs | 800389BC | 8005488C |
| pickup_health_urn | 800389EC | 800548BC |
| pickup_extra_life | 80038A1C | 800548EC |
| pickup_mana | 80038A58 | 80054928 |
| pickup_strength | 80038A90 | 80054960 |
| bridge_icon_award | Bridge 802EF178 | BRIDGE.OVR 801334AC |
| fire_icon_award | Fire 802F0EBC | FIRE.OVR 80135730 |
| water_icon_award | Water 802F2448 | WATER.OVR 80136CCC |
| wind_mixed_icon_award | Wind 802F2CB4 | WIND.OVR 801374E8 |
| earth_key_award | Earth 802F52B0 | EARTH.OVR 801396F8 |

These pairs come from record position, not from comparing the callback
bodies. The labels are the repository's existing N64 labels, and no PS1
names were added. The Wiki's callback list omits 80054928. Here it pairs
with the N64 mana callback.

## 5. Implications for high-framerate rendering

1. **Keep simulation at the original dispatch cadence.** Run one dispatch per
   at least two retraces and feed the dispatcher the same *extra* value. A
   60 Hz dispatch would halve or shorten most waits, not uniformly (the
   latency table above). It would also double every dispatch-locked
   movement and animation rate.
2. **Doubling animation advancement is not equivalent.**
   * The phase player rounds odd tick counts.
   * The rate timer counts calls.
   * Waits subtract extra+1.
   * Contact uses the current pose's bounds (Omega V).
   
   No single multiplier preserves all four.
3. **Interpolate presentation only.** Interpolate between two completed
   simulation states: positions, camera and scene transforms. Keep the
   discrete pose. Sprite pose selection and its bounds are gameplay state. A
   renderer may hold or blend images, but must not select poses between
   dispatches.
4. **Decide the slowdown policy explicitly.**
   * A native build that always presents extra = 2 reproduces the game at a
     steady 30 Hz, with no slowdown.
   * Reproducing console slowdown needs the original's extra distribution.
     That distribution is runtime-only and differs per console.
   * Either choice changes some timing compared with one of the consoles.
     This is an owner decision.
5. **Undrawn loops** run at CPU speed on both consoles. A native build should
   pace them deliberately, not inherit host speed.
6. **Presentation needs** are the PS1 palettes and textures, the PS1 camera
   and projection, and per-platform image sets behind the shared scripts.
   Mesh detail (PS1 faces) is presentation-only on 7 stages.

## 6. Implications for future Randomizer integration

* The ordinary pickup layer agrees on both platforms. All 84 records agree
  in every non-pointer word and the callbacks pair one-to-one. A Randomizer design
  expressed in record terms (slot, item ID, stage) carries over. Patch sites,
  overlays and callbacks remain per-platform, as the Wiki's unsafe-conclusions
  list requires.
* 26 enemy banks agree as aligned groups, so enemy substitution reasoning
  about animation content is likely to carry over, after a field-level
  check. Resource IDs differ (§2), so a substitution
  table needs a per-platform ID column.
* 11 of 12 collision files agree as aligned groups. Bridge-specific logic should be validated
  per platform.
* RNG: same algorithm and the same seeding structure. A seeded Randomizer
  should not depend on reproducing the in-game RNG across platforms. Its
  placement decisions should come from its own seeded generator.
* The PS1-only banks HEADLESS, HOUND and PGRUNT5 are possible PS1-specific
  enemy resources. Their use is unexplored, and no claim about them is made.

## 7. Verification results and remaining uncertainties

| Check | Result |
|---|---|
| `tools/prism_timing.py` | 29 pins; 72 dispatches per platform (144 executions) equal the model; 24 paired phase and 24 paired rate cases agree |
| `tools/prism_assets.py` | Output as quoted in §2 and §4; every `require` passed |
| `tests/research/test_prism.py` | 10 media-free tests pass |
| Tracker checks | See the PR |
| N64 baseline | No N64 source, config or build input changed |

What this campaign could not verify:

* **No runtime.** The real distribution of *extra* per console is unknown.
  Slowdown frequency, the Temple boot, the movies and any visual result are
  unverified.
* Bounded execution hooks the context switch, the wait and the interpreters.
  Their callees are not paired.
* Pixel comparisons use indices without palettes.
* Byte-order classes count aligned groups. Two different values could be
  equal under a swap by coincidence, and a group can span two fields. The
  26 clean banks also match structurally (image counts and dimensions),
  which makes coincidence unlikely, but neither the banks nor the 11
  collision files were decoded field by field.
* The SSEQ multiset match ignores sequence identity. Equal bodies at
  different indices are not mapped.
* The pickup callback pairs come from record position.
* The PS1 seed bits and the 800D7F6C halfword are identified by instruction
  shape only.

## 8. Roadmap for Prism II and later

1. **Runtime cadence traces**, the highest value. Record *extra* at each
   dispatch on both consoles or accurate emulators, in the same scenes. This
   tells a native build what slowdown to reproduce. Use the user's runtime
   validation, as AGENTS.md requires.
2. **PS1 palettes and TXD/TSQ textures**, with synthetic fixtures. This is
   the precondition for any PS1-style presentation.
3. **PS1 camera, projection and GTE behavior.** Compare with the N64
   projection in omega10-scene.md.
4. **Bridge scene and collision diff**, scoped to the edited groups.
5. **Sub-Zero phase 7.** Find the selector and decide which script a native
   build follows.
6. **PS1 decision-engine pairing**, from the 92 random_uniform sites (Sigma's
   recommendation, still open).
7. **HEADLESS, HOUND and PGRUNT5.** Find their loaders and users on PS1.
8. **PS1 profiling hook consumers** (gp+0xB88 and gp+0xB50).
9. **Movies and sample banks**, only if PS1 media is in scope for the port.

Keep each item scoped to one subsystem with its own evidence labels. Do not
transfer N64 addresses or signatures without the per-item evidence shown
here.
