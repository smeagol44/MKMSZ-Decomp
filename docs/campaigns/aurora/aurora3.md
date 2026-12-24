# Aurora III · Bringing the engine to life

22 December 2026 · [PR 174](https://github.com/smeagol44/MKMSZ-Decomp/pull/174) ·
[Build](../../../absolute-zero/README.md) · [Launch and device checks](../../../absolute-zero/RUN.md) ·
[Call ledger](aurora3-calls.tsv)

A live ROM launch now starts a sparring match against a staff fighter
in Temple. Hold guard for the first kick. Release it, approach, then
attack before the opponent completes a swing. Hits interrupt work on the
other controller. Watch the two health bars, try a jumping crossover,
turn back and finish a round. The next pair enters after a 52-tick hold.
F1 hides diagnostics while keeping the score. Use `--solo` for the
[Aurora II](aurora2.md) route the owner tested on Linux.

## Scope and provenance

Base `7ccbfe4` includes [Prism III](../prism/prism3.md) and
[Delta IX](../delta/delta9.md). Code and package candidate
[`b91f965`](https://github.com/smeagol44/MKMSZ-Decomp/commit/b91f9658289ddd99dfa9e0d8385de72ff15af02b)
has native tree `8bb153438db76571e834164ddc3db929ee15e67a`.
The [projection](../../../absolute-zero/practice/project.py) selects matching
global definitions in this checkout and emits build-local C. It keeps
the target sources and period toolchain independent. Use the
[character tables](../sigma/sigma2-catalog.md), [collision study](../omega/13/omega13-collision.md),
[resource map](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/ROM-Overlay-and-Resource-Map.md)
and [encodings](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Data-Structures-and-Encodings.md)
as context. File, palette, animation and action bindings here come from the
authenticated N64 image.

The fixed duel verifier entered **117 distinct projections from 75 units**.
Solo entered 110. Their union contains 162 entries from 94 units, of
which 52 functions were absent from the solo trace. The ledger gives
exclusive extents, source and call counts for both headless runs.
These are path observations. They do not change the general host profile,
matching credit or count of independently verified translation units.

## Runtime boundaries

| Area | Recovered execution in the duel verifier | Host responsibility |
|---|---|---|
| Scheduling | 80028280 pool initialization, 8002830C six clones, 80028610 dispatcher ×931, 80028794 waits ×1,200, 80032CD4 installs ×26 | Exclusive stack handoff, input edges and the 30 Hz clock. Normal dispatch mode only. |
| Player and opponent | 80028F3C player ×34, 80004800 approach ×12, 80007C70 turn ×19, 80007914 random action ×11 | Start positions, two 100 HP bars, 12-tick pauses and a guard every third choice. No stage AI loop or reactive interrupt table. |
| Combat | 8002BA04 strike wrapper ×19, inset 8002E2C0, input and action block tests, 8002E1FC damage ×19, 8002E078 reaction installs ×17, 80053520 setup, 800536F8 history, XP and tier arithmetic | Flat contact test, response selection, stun, knockout and round policy. Short combo starters only. XP stays in memory. |
| Lifetime | Six actor allocations, insertions and removals. Six controller removals. Eight palette acquisitions and releases, two uploads and two final frees. | Eight host actor slots, authenticated banks, converted colors, host texture storage and the session reference per bank. |
| Presentation | Local Temple geometry, descriptor binding and 446 calls to 80065E00 across the two banks | Midpoint camera, draw order, sprite placement, palette transparency, HUD and GPU submission. |

The [encounter](../../../absolute-zero/practice/encounter.inc) runs on the
existing simulation worker. The dispatcher owns time. Two [SDL threads](../../../byward/execution/coroutine.c)
serve as suspended C stacks. A resume blocks the dispatcher until that
process yields. A replacement resets the next entry and unwinds on its
own thread. No jump crosses threads. Tick zero primes the list, then the
outer mailbox exchanges one snapshot per tick. Input history can install a
player request before dispatch. A hit on a controller that already ran
takes effect on its next turn through the list. The presenter interpolates
both positions, keeps discrete animation frames and cuts on round changes.

Files 87 and 88 have different relative bases, script tables, dictionaries
and palettes. File 88 uses index zero as the host transparency key.
Applying file 87's control-bit rule made the opponent nearly invisible
in an early visual check. Each decoded bank holds one palette reference.
Each actor retains a second reference to its own palette. Shutdown wakes
and joins the stacks before unlinking actors and returning slots. The
live count returns to two references between rounds and zero at shutdown.
A startup failure after the first stack is covered by a test.

The four near choices come from the kind-0 table rooted at 800A370C.
The fixed duel reached 80006A84 seven times, 80006E88 three times and
80006B7C once. The fourth target, 80006EBC, gets no credit on this tape.
No ROM address becomes a native function pointer without a reviewed
mapping. The session uses the existing SDL3 and SDL_GPU boundary.
An additional console service framework would duplicate stack ownership
on this path. No new dependency or license was added. No graphics task
or RT64 compatibility claim follows from this sprite and mesh renderer.

## Behavioral checks

Use the [private commands](../../../absolute-zero/README.md#optional-comparison-with-the-original-instructions)
with an owner-supplied, read-only USA Rev. 0 image. No private image,
capture, or extracted resource belongs in CI or a package.

* GCC 14 and Clang 19 with AddressSanitizer and UndefinedBehaviorSanitizer
  passed nine CTests, including repeated synthetic rounds, allocation
  failure, wait order, pool reuse and palette reference sharing.
* Solo retained digest `f33831c0` and the original call log. All 931
  snapshots agreed with stock instructions across 20 fields. Withholding
  floor refresh still diverged at tick 158.
* Duel produced `6d82f43a` after 930 ticks. The player landed five hits,
  received twelve, and each side blocked once. Both sides won one round.
  Four actors had retired by the last snapshot. Shutdown retired two more.
  The event verifier and window replay use different input injection paths.
* [Stress driver](../../../absolute-zero/tests/encounter.c) exercised 20,000 ticks
  per input sequence, decoding both poses every tick. The repeated movement
  tape and seeds 2, 3 and 1234 ended at `9b7b670f`, `2ea3c4b3`,
  `0596d374` and `6ce15d64` under sanitizers. Early failures exposed an
  interrupted jump that never completed its landing and the previously
  unsupported multi-hit XP path. The replacement now finishes the fall
  and accounts for the reward without spawning the target popup.

### A bounded check against 8002BADC

[contacts.py](../../../absolute-zero/tests/contacts.py) feeds native positions,
bounds, inputs, action and target health into a MIPS guest for each strike.
It executes the original dispatcher including the hull and damage code
and intercepts process installation to check the recipient. The lane has
no intervening block in these trials. XP begins below unlock thresholds.
A deliberate displacement of the first victim by 1,000 units turns its
blocked contact into a miss.

| Attacker | Miss | Contact | Compared |
|---|---:|---:|---:|
| Player | 6,370 | 734 | 7,104 |
| Opponent | 399 | 711 | 1,110 |

The 3,720-tick combined tape and four stress sequences gave **8,214
agreements** on result, remaining HP and reaction installation count
and owner. Five earlier differences came from a second strike against
a zero-HP player. The host now marks the victim protected during the
knockout hold and prevents a fresh approach. This is an explicit round
policy. Agreement is conditional on those supplied states.

Native 8002BADC remains a host service. It uses the current descriptor
bounds, recovered inset helper, scaled strike spans, corner and center
samples, and a player-side radius test. It assumes zero yaw and a common
plane. It cannot establish the original stale-stack edge cases, rotated
hulls, intervening obstacles, general reaction selection, or full encounter
timing. No withheld target implementation was promoted.

### Presentation

Offscreen Linux SDL_GPU Vulkan on llvmpipe, 640 × 360, overlay enabled.
Each 31-second replay finished all 930 ticks with zero late events and
the same duel digest. These are CPU submission measurements. No physical
display rate or controller latency was measured.

| Requested FPS | Frames | Submission FPS |
|---:|---:|---:|
| 60 | 1,851 | 59.72 |
| 120 | 3,691 | 119.15 |
| 144 | 4,312 | 139.17 |
| 240 | 7,075 | 228.62 |

## Candidate packages and owner checks

[Native CI run 51072577004](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51072577004)
passed on Linux GCC, Linux Clang, Windows clang-cl and Steam Runtime.
An earlier Windows job exposed a local `process.h` shadowing the CRT
thread declarations. The candidate uses `scheduler.h`. All downloaded
ZIPs passed the workflow's SHA-256 check. The Linux and Steam Runtime
downloads retain the original inner tarball and execute bit. Windows
uses the original ZIP. Each contains the application, SDL, dependency
notices and `RUN.md` only.

| Owner archive | SHA-256 |
|---|---|
| Aurora-III-Linux-x64.tar.gz | `24f3210a06587bed473d4b94bfb972b2b1d1775dc1b19c522fa5bc8fe3efa270` |
| Aurora-III-Windows-x64.zip | `8a7448c9cdf6ee3207f0fcc0a6dd2a126b6b7e0633379a9ad0e91bcf19f5ca69` |
| Aurora-III-Steam-Deck.tar.gz | `fb4bc2a10bb7a31f694bb982826b4fce5fea7c842aa5ae7ceab931cf0b1c3a81` |

Both Linux builds and the Steam Runtime 3 binary produced identical
headless solo and duel logs with the local image on the Linux host.
The delivered Linux and Deck packages each completed Night Signal
(`a7755c63`), solo and duel window replays there. At a 120 cap the
duels submitted 3,652 and 3,617 frames respectively. A separate local
instrumented build fed guard, move, attack, jump, overlay and quit keys
through SDL's live event queue. Both fighters landed hits and blocked.
The environment could not start a local X server. Local graphics runs
used offscreen Vulkan. CI tested media-free windows and synthetic
encounters, including Windows and the Steam Runtime container.

The [owner checklist](../../../absolute-zero/RUN.md) covers the remaining
tests. Confirm the Linux movement feel again, Windows with local
media, actual Deck controls and suspend, focus, hotplug, fullscreen,
GPU presentation and physical latency. The Linux owner result at intake
was for Aurora II. This build has no physical device sign-off.

## Target preservation

Ran `make n64-check ROM="$ROM" ULTRA="$ULTRA"` at intake, retained
`build/functions-O2.json`, then repeated with `PREVIOUS` pointing to that
copy. The reports compared byte for byte. Assembly, mixed and external
SDK builds all matched SHA-256
`9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6`.
Both checks used unchanged N64 and config trees. The baseline stays at
2,255 exact functions, 723,444 of 811,908 mapped bytes (89.1042%),
zero maintained nonmatching C and no new matching credit.

## Next work

1. Compare one complete hit and recovery under original scheduling,
   including a guard, an airborne interruption and landing. Replace the
   remaining reaction policy only when the continuation is known.
2. Verify floor transitions, actor separation and camera constraints
   beyond the two-block lane. Keep the independent solo and contact tests.
3. Extend the enemy decision loop and resource ownership to one real
   spawned effect. Preserve the existing device comparison when changing
   presentation. Audio, pickups, specials, throws, menus, full stage play,
   saves and optional console slowdown remain outside this build.
