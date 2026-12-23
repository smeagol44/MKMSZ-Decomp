# Task 8B · Large-function and gameplay recovery

Baseline: merged PR #9 (4ef42ec), 887 matches. This branch has since been merged with `main` up to 40ee407 (Tasks 8A and 8C and the later Astra and Duet PRs). No emulator or gameplay automation was used. All three builds (assembly, mixed and external SDK) still produce the original ROM, SHA-256 9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6.

## Result

**Task 8B adds 42 exact functions and 64,740 bytes. 33 of them are larger than 1 KiB and 41 are at least 512 bytes.**

| Tree | Matching functions | Matching bytes | Share of 811,908 mapped CPU bytes |
|---|---:|---:|---:|
| `main` at 40ee407 (merged coverage) | 1,011 of 1,015 | 136,200 | 16.78% |
| This branch (main plus Task 8B) | 1,053 of 1,055 | 200,940 | 24.75% |

All 1,011 digests from `main` are kept. No Task 8B range overlaps a matching range on `main`. The all-game function denominator is still unknown.

| Unit | Scope | Functions | Bytes | Starts |
|---|---|---:|---:|---|
| [pad_menus](../../../../src/n64/resident/ui/pad_menus.c) | global | 14 | 15,876 | 80076088, 800766BC, 80076D74, 8007739C, 80077D48, 8007816C, 80078A18, 80078C40, 80079A00, 80079F3C, 8007AF38, 8007B410, 8007B690, 8007BC44 |
| [scroll_panels](../../../../src/n64/resident/ui/scroll_panels.c) | global | 8 | 10,704 | 80020410, 80020A14, 80021014, 80021520, 800219A8, 80021EB4, 800223C0, 80022C58 |
| [temple_crushing_column](../../../../src/n64/overlays/temple/temple_crushing_column.c) | temple | 2 | 6,068 | 802EFCC4, 802F0AD0 |
| [wind_gusts](../../../../src/n64/overlays/wind/wind_gusts.c) | wind | 2 | 5,424 | 802F0E7C, 802F4578 |
| segment_8004_w3, now in [ice_specials](../../../../src/n64/resident/combat/ice_specials.c) and [enemy_specials](../../../../src/n64/resident/combat/enemy_specials.c) | global | 3 | 4,804 | 800413DC, 80041E54, 8004AB84 |
| segment_8007_w4, now in [inventory_display](../../../../src/n64/resident/ui/inventory_display.c) and [experience](../../../../src/n64/resident/inventory/experience.c) | global | 3 | 4,376 | 800728B0, 80073E74, 800750F0 |
| [stage_start_boss_rooms](../../../../src/n64/resident/world/stage_start_boss_rooms.c) | global | 2 | 4,076 | 80011070, 80011780 |
| [earth_pillar](../../../../src/n64/overlays/earth/earth_pillar.c) | earth | 1 | 3,932 | 802F2038 |
| segment_8005_w3, now in [recovery](../../../../src/n64/resident/combat/recovery.c) and [slide_and_uppercut](../../../../src/n64/resident/combat/slide_and_uppercut.c) | global | 3 | 3,144 | 80054218, 8005601C, 80057478 |
| [segment_8003_w2](../../../../src/n64/resident/combat/water_god.c) | global | 1 | 2,952 | 8003E5F8 |
| [prison_crusher](../../../../src/n64/overlays/prison/prison_crusher.c) | prison | 1 | 2,580 | 802EEF04 |
| [package_decoder](../../../../src/n64/resident/resources/package_decoder.c) | global | 1 | 672 | 8007C620 (Task 7 nonmatch) |
| [audio_clock](../../../../src/n64/resident/audio/wess/wess_tick_service.c) | global | 1 | 132 | 80083D38 wess_tick_service (Task 7 nonmatch) |

The per-worker notes give hedged observed behaviour, type and signature decisions, and the evidence for each function: [W1](W1.md), [W2](W2.md), [W3](W3.md), [W4](W4.md), [W5](W5.md), [W6](W6.md) and [W7](W7.md). Unit names describe a subsystem only where the code supports it. pad_menus holds controller-driven menu and save-slot screens, and scroll_panels holds the scrolling picture panels. The other units keep address or overlay names until a subsystem is established.

## Nonmatches

| Function | Task 7 | Now |
|---|---|---|
| 8007C620 package decoder | 2 edits | **Exact.** Copying the output pointer parameter into a local moves `words = 1` into the stock slot. |
| wess_tick_service (IDO) | 4 edits | **Exact** with `volatile` on `wess_elapsed`. The qualifier is inferred from codegen only. The original declaration is unknown. |
| 8006A594 | 2 edits | 2 edits. Two `li` with equal scheduler priority are ordered by INSN_LUID. The sibling 8006F588 has exactly the order the plain source gives. Parameter copies, casts and a 10-minute permuter run did not change it. |
| actor_list_insert | 45 edits | 44 edits. The 32-byte frame with no stack access looks like a pseudo spilled after loop-invariant motion (see W7). Not resolved. |

The four explicit register bindings stay. No new evidence supported an alternative.

## Shared changes

* `src/n64/include/actors.h`: `Actor.pad104[4]` is split into `short field104` and `pad106[2]` (W3, 800413DC). Size asserts are unchanged.
* `tools/coverage_map.py`: scroll_panels and pad_menus are mapped to `state_panels`, and stage_start_boss_rooms to `actor_process`.
* `tools/workbench.py` (new, diagnostic): `draft` writes an m2c draft with the project vocabulary, restart folding and known labels. `check` compiles one file, links it at the stock address and diffs it against the ROM without a manifest row.
* New analysis labels are appended to `config/symbols.ld` and `config/overlay_*.ld` under `/* Task 8B Wn */` headers. They make no claim about original names.

## Compiler discoveries (GCC 2.7.2 -O2 unless noted)

* **Constants in registers.** When the ROM rebuilds a constant in a temporary register just before use instead of folding it, the source held it in a local set once. The pseudo is spilled and reload rematerializes it. A `u16` local was needed where only some identical arguments rebuild it (80020A14). A loop bound compared with `slt` against a saved register comes from a variable assigned before the loop, because GCC 2.7 has no cross-block constant propagation (802F0E7C, 802F2038).
* **Constant in a local changes allocation.** Holding a call argument such as `controller_wait(2)` in a local changes allocno priorities even when the constant itself is rematerialized. This swapped two saved registers into the ROM order (800223C0).
* **Parameter copies.** Copying a pointer parameter into a local before advancing it changes scheduling (8007C620).
* **Missing arguments.** An empty `jal` delay slot followed by a reload of a0 means the callee was declared without that argument (800728B0, as with Task 7's 8006E15C).
* **Dead epilogue after endless loops.** Process functions that end in `for (;;)` still emit a detached epilogue. `build/entries.tsv` stops before it, so the manifest end must include it. Task 7 overlay matches already follow this.
* **Store order.** The scheduler keeps the relative order of stores to one object. Copying the order from a sibling block that already matches is a cheap first try (80011780). Chained assignments `a = b = 1` load both addresses before either store (802F0E7C).
* **Load order.** Operand order in a comparison sets the order of the loads: `REC.x > (p->x >> 8)` loads REC first. Writing a player access in each arm of an if/else instead of caching it lets CSE give the ROM's load order (802F4578).
* **Absolute value forms.** `if (a - b >= 0) d = a - b; else d = b - a;` gives `subu; bltzl; subu` and stops CSE carrying globals across the join. The ternary and `if (d < 0) d = -d` forms differ.
* **Duplicated stores in both arms.** These are later cross-jumped and leave a lone reload in the join block (802F0E7C).
* **Index loops.** An index loop `for (i = 0; t[i].id != -1; i++)`, not a pointer loop, gives a first test on the absolute address and a strength-reduced body.
* **Post-increment in tests.** `if (n++ & 1)` keeps the old value in a temporary, as the ROM does.
* **Stack slots.** Spill slots and unused `volatile` locals get stack slots in declaration order. Reorder declarations to permute slots.
* **Delay-slot copies.** A constant assigned right after `if (...) call();` is copied by reorg into both the branch and the call delay slot (802F0AD0).
* **Scheduler ties.** Two independent constant loads ready together are ordered by INSN_LUID. When siblings differ only in that order, one plain source reproduces only one of them (8006A594).
* **IDO 5.3 globals.** A `volatile` neighbouring global in a read-modify-write can move a value from t9 to v0 without changing any load or store (wess_tick_service).

## Single-worker rounds

[Round 1](single-worker.md) (PR #33) added `tools/order_search.py` and no match. [Round 2](single-worker-round2.md) added five wind functions (6,940 bytes) in the unit [wind_stage_events](../../../../src/n64/overlays/wind/wind_stage_events.c): 802ECE30, 802EE4D4, 802F08EC, 802F24D0 and 802F4E2C.

## Unfinished work

Every claimed target that is still unmatched is released. [ownership.tsv](ownership.tsv) keeps the original claim list for reference. Work in progress:

| Target | Bytes | State |
|---|---:|---|
| wind 802F2DA8 | 2,148 | 6 edits after the single-worker run ([single-worker.md](single-worker.md)), down from 18. Round 2 found no improvement ([single-worker-round2.md](single-worker-round2.md)). Source in [experiments/task8b](../../../../experiments/task8b/overlay_wind_802F2DA8.c), labels in the matching `.ld` file. |
| fortress 802ED6FC | 4,716 | 110 edits, mostly saved-register swaps. Parked, source not kept. |
| global 8005BFB0 | 6,664 | 352 edits after one round. Not resumed. |
| 8006A594, actor_list_insert | 516, 132 | See Nonmatches. |

Untouched large targets include 8002BADC (9,520 B), 80028F3C (8,480 B, address-only root), 80012E04 (5,328 B), 80036964, 8001205C, 80039564 and most fire, bridge and water overlay roots. The 23 roots with jump tables are candidates once rodata placement is supported.

## Method and cost

Workers W1–W6 each took an address range or a set of overlays. W7 took the nonmatches. Each worked in its own git worktree and build directory and committed only exact matches. Each round was merged here by union of the manifests, with the census snapshot regenerated and the full build, external SDK build, unit grouping and tests rerun. Four rounds of six or seven parallel workers each used up the 5-hour usage window in about 12 to 15 minutes. Follow-up rounds of this task should use at most two concurrent workers.

## Reproduction

```sh
make verify verify-sdk test ROM="$ROM" ULTRA=../ultralib
python3 tools/units.py
python3 tools/trial.py "$ROM" pad_menus
python3 tools/workbench.py --rom "$ROM" check global 8003E5F8 8003F180 src/n64/resident/combat/water_god.c
```
