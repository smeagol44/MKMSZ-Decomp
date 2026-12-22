# Operation Sigma · Semantic Recovery II

Sigma is a semantic campaign. It adds no matching bytes. It reviews the
resident enemy decision engine, the address range from `80003B54` up to
`8000D080`, and the shared random generator behind it. Before Sigma,
252 of the range's 267 exact functions were unclassified. Every function
in the range now has a reviewed row. Each table, constant and gate that
the rows rely on is checked by a reproducible probe against the stock image.

Started from `18f88d0` (merge of #156). Evidence tool:
[`tools/sigma_engine.py`](../../../tools/sigma_engine.py). Ledger:
[`config/semantics/sigma-engine.tsv`](../../../config/semantics/sigma-engine.tsv).
Contracts: [`config/contracts/sigma-engine.tsv`](../../../config/contracts/sigma-engine.tsv).

## Accounting

| Measure | Omega XIII | Sigma | Change |
|---|---:|---:|---:|
| Exact functions | 2,253 | 2,253 | 0 |
| Matching C bytes | 721,472 / 811,908 (88.86%) | 721,472 / 811,908 (88.86%) | 0 |
| Descriptive names | 1,018 | 1,070 | +52 |
| Established | 947 (323,632 B) | 1,124 (354,556 B) | +177 |
| Partial | 196 (80,796 B) | 276 (87,212 B) | +80 |
| Unclassified | 1,110 (317,044 B) | 853 (279,704 B) | −257 (−37,340 B) |
| Types / fields / signatures | 92 / 431 / 215 | 93 / 440 / 234 | +1 / +9 / +19 |

`tools/semantics.py --record "Sigma"` recorded the checkpoint in
[semantic history](../../../tracker/records/semantic-history.tsv). The new
ledger adds 257 rows. One existing row, `80005104`, moved from partial to
established. Two existing field contracts were extended. The 52 renames
change only spelling. [`tools/rename_function.py`](../../../tools/rename_function.py)
applied them and appended migration rows with unchanged digests.

## Subsystems

### Shared random generator (Engine math)

Six N64 routines form one generator. The PS1 executable has six counterparts
in the same order.

| N64 | PS1 | Name | Result |
|---|---|---|---|
| 80015E44 | 80032B78 | random_seed | x, b and the counter (a·b/3, truncating) |
| 80015EA4 | 80032BBC | random_step | new 16-bit state, sign-extended |
| 80015F28 | 80032C24 | random_word | product of two steps, published at 800C11A4 |
| 80015F80 | 80032C74 | random_uniform | 1..n, or 0 for n = 0 |
| 80015FD8 | 80032CC4 | random_spread | 1−limit..limit |
| 80016008 | 80032CF4 | random_permille | 0x8000 when (word>>7) mod 1000 < n |

State is N64 x = 802E823A, b = 800B7574 and counter = 800B7576. On PS1 it is
0x800D80DC, 0x800D7B54 and 0x800D7B58, with the product at 0x800D81A0.
`--part rng` runs every routine on both machines from shared seeds. All 7,200
results equal the pure `RandomModel`. This establishes that the
generator *algorithm* is the same on both platforms. It does not establish
that the platforms share seeds or call order. The N64 input setup at `800145D8` seeds from two
CP0 Count samples. `retrace_input` then adds the first pad word to x on
every retrace, so N64 sequences depend on input timing.

### Enemy decision engine (Enemy decisions)

The engine is a set of restartable controller routines. Every decision ends
in one of three ways. A restart replaces the controller's saved context
(RESUME, `src/n64/include/restart.h`), a call to `action_exit` (`800328FC`) never returns,
or a helper returns to a caller that does one of those two things.

```
enemy_decide (80003B54)
 ├─ kind 0x1D → tagged routines; kind preamble 8000BB00
 ├─ enemy_roll_idle (800061E0) ─ chance rows → enemy_idle_random (80005D74)
 └─ enemy_select_band (80003E68)
      ├─ idle when player invisible (+6BC 0x1000), dead, other floor segment
      │  (trait 0x400 with +6D2 mismatch) or |dy| > 0x6E00
      └─ args[1] = pixel distance; restart into a band
           <120 close 800045A8 · <140 near 80004390 · <300 mid 80004288 · far 80004190
              each band: engage chance → special routine, else
              enemy_run_random_action (80007914) over a kind list → action_exit
```

Running alongside every wait loop, `enemy_poll_reactions` (`80008B48`) watches the
player action. When it changes to a nonzero value, the hook calls
`800A4364[kind][action>>8][action&0xFF]` once.

**Level.** `difficulty` (802E7DC8) plus Controller `+6D0`, clamped to 0..9,
indexes ten-halfword per-mille tables at 8009A6E4 (engage), 8009A728,
8009A810, 8009A850 (counter) and 8009A864 (repetition gate). The repeat
thresholds at 8009A878 are `[3,3,3,2,2,2,2,1,1,1]`.

**Idle.** Each chance row is eight bytes: a per-mille halfword, a pad and
an entry. All six rows at 8009A6F8..8009A720 restart into
`enemy_idle_random`. `enemy_roll_idle` picks 600, 400, 300, 200 or 100 per
mille for levels below 0, 2, 4, 6 and 7. Level 7 and above never idles
by chance. A locked enemy always idles: this covers Controller `+6AC`, demo playback (8009AFF6)
and the scripted lock byte 800BF2E4. The locked idle lasts a fixed 1200 ticks.
Otherwise the idle lasts 47..110 ticks. Only the enemy nearest by X has `+6AC` cleared
(`mark_nearest_enemy_by_x`), so a crowd engages one enemy at a time.

**Action lists.** Eight kind-indexed arrays of 30 pointers. Each list is a
count followed by entries, and `enemy_run_random_action` picks one uniformly.

| Array | Consumer | Kinds with lists |
|---|---|---|
| 800A32B4 | far band | 28 |
| 800A34C8 | mid band | 28 |
| 800A370C | near band | 28 |
| 800A3948 | close band | 28 |
| 800A3AF4 | 80004784 (no incoming reference) | 28 |
| 800A3CDC | enemy_pursue_and_choose | 28 |
| 800A3E98 | 8000534C (level ≥ 5) | 28 |
| 800A405C | 80006A84: read before its exit, dispatch unreachable | 28 |

Kinds 4 and 0x19 have no lists. The arrays hold 503 slots naming 107
distinct maintained starts. Every slot is the exact start of an exact
function.

**Reactions.** The matrix covers 24 kinds and 1,613 slots. Kinds 2, 5, 7 and
22–24 have no rows, and kind 12 lacks row 0. Many entries apply `enemy_react_by_repetition` (`8000B630`) with one of eleven
reaction pairs (8009A7B4, 7BC, 7C4, 7D8, 7E0, 7E8, 7F0, 808, 824, 82C,
834). The repetition reaction counts the action among the last six
recorded attacker actions. The history is 802C198A for non-players and
80111C60 for the player, fed by `800536F8`. At the level threshold it runs
the pair's second entry. Otherwise it may decline (8009A864 roll) or
choose between the two entries (8009A850 roll).

**Traits.** `enemy_apply_kind_traits` (`80008B00`) ORs the word at
`8009A644 + 4·kind` into `+6BC`. The engine branches on bits 0x8, 0x10,
0x20, 0x40, 0x80 and 0x400. Each bit is named only by its branches (for
example, 0x10 sends every band to its list instead of the engage routine, and 0x400 requires the same floor
segment). No gameplay label is claimed.

**Kind process words.** 8009A73C holds an optional per-kind process:
kind 7 → 80009490, 8 → 8000C450, 11 → 8000BF38, 27 → 8000CCFC,
28 → 8000CF1C.

### Collision queries (Strike contact)

`8002BA04` wraps the collision core `8002BADC`. Its second argument
selects the mode: 0 requests contact and 1 queries the strike. A
census of direct calls (`--part strikes`) finds 73 sites, with 70 contacts and
3 queries. All three queries are in the decision engine:

* `enemy_restart_if_strike_connects` (80008174) with record index 0, 4 or 8;
* `decision_query_player_strike` (8000889C) with the player made current
  and its `+6C2` record;
* `8000B34C` with record 8.

## Architectural relationships

* **Restart discipline.** Decision routines never return to their caller
  after a decision. `enemy_end_action` (8000B830) calls `action_exit`,
  which never returns. Code after it is dead, including the dispatch of the
  `800A405C` list in 80006A84 and the second exit in 80006F8C. The list
  pointer itself is still loaded before the exit (below).
* **Reaction save and restore.** `enemy_poll_reactions` copies args[6] to
  `+698` and args[7] to `+694` before calling the matrix. Reaction entries
  that decline copy them back. The markers 0xDEAD, 0xDEADBEEF and 0xABCDEF
  bracket the call.
* **Global gates.** Four gates suspend decisions or reactions: demo playback 8009AFF6, the scripted lock
  800BF2E4, the reaction gate 802E82B0 and the pursuit abort 802E7DE8. Only
  the nearest enemy is released by `+6AC`.
* **Shared random stream.** The AI, the effects and the stage code draw
  from one generator. Any added draw changes every later decision.

## Recovered types, fields, signatures and semantics

* Type `Decision` (src/n64/resident/ai/decisions.c): `test` per mille and `entry`.
* Controller fields: `+6D0` level bias, `+6A4` last reacted player action,
  `+698`/`+694` saved args[6]/args[7], `+6D2` floor segment index, `+6C2`
  player strike record for queries, `saved_entry` restart bookkeeping
  (bit 30 per poll).
  The existing `+6BC` and `+6AC` contracts gain the enemy trait and crowd
  idle consequences.
* 19 signatures: the six random routines, the level gate, list runner,
  chance restart, repetition reaction, history counter, strike query and
  restart, idle, the three movement loops, `enemy_floor_ahead` and
  `action_exit`.
* 52 descriptive names. The `enemy_` and `decision_` prefixes mark the
  engine, and `random_` marks the generator. `action_exit` is shared by
  player and enemy.

## Contracts established or disproven

Established by execution (`--part engine`, 709 synthetic cases):

| Probe | Cases | Contract |
|---|---:|---|
| levels | 72 | Level sum clamping, table indexing and per-mille gate |
| lists | 328 | Every list slot is reachable by its uniform index and exits |
| chance | 88 | Row selection for every level and lock, and the restart entry |
| bands | 108 | Band thresholds and the four idle gates |
| hook | 10 | Reaction gating, once-per-action dispatch, save/restore |
| repeat | 84 | History count, thresholds and both rolls |
| waits | 27 | Return values of the three wait loops |

Disproven or bounded:

* The list array `800A405C` is **read but never dispatched**. Its only
  user is 80006A84, which loads `800A405C[kind]` (`lw $16`) before calling
  `80032F7C` and `enemy_end_action`. Only the following 80008740 test and
  the `enemy_run_random_action` call are unreachable. The table read is
  part of the behavioral contract: a port must keep it and must not treat
  the table as unused. The entries `80007DAC` and `80007EAC`, which are
  referenced only through this list, are never dispatched with stock code.
* `80008AF8` and `800086B4` always return 0x4000. The branches that test
  them (`8000AFA8`, `80008A30`, `8000AB48`, `800063A8`) are fixed in
  stock code.
* Every entry of the kind halfwords at `800A310C` and `800A3148` is −1.
  So `8000538C` and `8000549C` always approach, and their 80059690 and
  8004AA4C calls are never taken with stock data.
* No direct writer of 802E82B0 or of a demo value ≥ 2 was recognized
  (`--part xref`). So with no recognized direct writer the reaction gate
  is not known to close, and demo recording has no recognized entry. The census reads lui/offset forms only. Computed or
  aliased stores remain possible, so this is a lower bound, not a proof.
* 34 functions in the range have no recognized direct, pointer or table
  reference. Their rows say so.

Reference census (`--part xref`, direct forms only):

| Address | Role | Reads | Writes |
|---|---|---:|---:|
| 8009AFF6 | demo playback | 18 | 4 |
| 800BF2E4 | scripted lock (byte) | 3 | 5 |
| 800EEC1C | player hold request | 10 | 71 |
| 802E82B0 | reaction gate | 2 | 0 |
| 802E7DE8 | pursuit abort | 8 | 4 |
| 802E823A | random x | 2 | 3 |

## Improved prior classifications

* `80005104` (xiii-collision): partial → established as
  `enemy_pursue_and_choose`. The earlier row left every resume target
  open. They are now the 800A3CDC list, the high-level list, 800065A8
  and the 80006A84 strike.
* `80015F80`: the established uniform draw is now `random_uniform` and
  is tied to its PS1 counterpart.
* `Controller.field6BC` and `Controller.field6AC` contracts gain the
  enemy trait and the crowd idle consequences.

## Remaining uncertainties

* 80 of the new rows are **partial**. Most call a routine outside the
  range, such as moves, specials or stage overlays, and they say
  "Callee unidentified". Their table references are listed in the limits.
* Trait bits, move entries (8009FB08 indices 16, 17, 18, 22 and 23) and
  stream numbers have no gameplay labels. Labels would need visual or
  PS1 evidence.
* The PS1 decision engine was not paired. The PS1 correspondence is
  established for the generator only.
* The `xref` census is a lower bound. A writer of 802E82B0 or a demo
  value ≥ 2 could still exist in computed or overlay code. The asm at
  8005F714 and 8005FB10 writes 802E7DE8 and is outside the C map.
* The rows describe stock data. A modified table (for example the
  randomizer's) can change which paths are reachable.
* Actor/controller lifecycle, animation state and resource/model
  management outside the decision engine got no new rows in Sigma. The
  campaign put its budget into the largest unclassified block (36,404 B).

## Findings for Omega XIV

1. `8002BADC` has exactly **two direct callers, both inside `8002BA04`**.
   Every external use goes through the wrapper's a1 mode.
2. Of 73 recognized wrapper calls, 70 request contact. The 3 queries are
   all AI decisions, using records 0/4/8, the player's `+6C2` and record 8.
   Test both modes. [Omega XIV](../omega/14/queries.md) found a kind-12
   effect and sound request before the ordinary query exit.
3. `8000889C` makes the player the current controller for its query and then
   restores the controller and actor. A collision trial must not cache the current controller
   across the call.
4. The probes in `tools/sigma_engine.py` run the AI against synthetic
   controllers with restart and exit as stop points. They can be reused as
   a behavioral regression for any 8002BADC change that reaches these callers.

## Recommended follow-ups

1. Pair the PS1 decision engine. Start from the random routines' callers
   and the 30-pointer arrays. Transfer a row only after the tables match.
2. Identify the move table 8009FB08 entries and the routines 80033CC8
   and 80033E48. Ten partial rows depend on them.
3. Look for computed writers of 802E82B0 and 8009AFF6 with the runtime
   tracer before calling either value permanently constant.
4. Extend the same method to the player controller's use of
   `action_exit`. Its decision-root branch was not traced.

## Reproduction

```sh
. .venv/bin/activate
PYTHONPATH=tools python3 tools/sigma_engine.py "$ROM" "$PS1_ZIP" --part all --verbose
python3 tools/semantics.py
PYTHONPATH=tools python3 -m unittest tests.test_sigma_engine -v
make n64-check ROM="$ROM" ULTRA=../ultralib PREVIOUS=<intake functions-O2.json>
```

The media-free tests cover the random model, the reference and strike
decoders on synthetic code, and the rename guards. The probes need the
private N64 image and the PS1 archive. Neither is committed.

## Verification

Recorded in the PR for the tested tree: `make n64-check` (−O2 2,253/2,253
exact, `asm.z64` and `mixed.z64` equal to the stock image, the external SDK
report identical, growth +0), `make test`, `tools/semantics.py`, the
dashboard and tracker checks, and `tools/register_constraints.py`.
