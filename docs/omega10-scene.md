# Omega X · Resident scene and presentation

## Two horizontal strips

Global 80023180–8002365C and 8002365C–80023A98 add 1,244 and
1,084 bytes to [scroll_panels.c](../src/scroll_panels.c).
[Book playback](../src/panel_book.c) selects them on times −5 and −6.
The names describe observed behavior. Both draw a 256-pixel image
next to a narrower strip, with a shared palette, text and four masks.
Each iteration waits two ticks. A new press of bit 2 can end either loop.

The [Omega hold](omega.md) concerns a halfword store through a possible
−1 texture index. The [Omega VII resource argument](omega7-render.md)
extends to both routines. They only run under the same stock dispatcher,
which resets storage and removes competing controllers. Both acquire
exactly twice before entering the draw loop. Even allowing all 256
palette buffers, the larger pair needs only (256 + 96) × 120 bytes
after width rounding. Both slots are released on either exit before
another page can acquire. The second slot is live at each draw-width
store (80023240 and 80023738). This does not assign an owner to
802E83E8 or change the unchecked failure behavior.

The extended [stock probe](../tools/trace_panel_resources.py) checks
that book 10 pages 3–6 are the only −5 dispatches. This accounts for
every path through the switch with no default initializer. The offsets
run 0→117, 117→117, 117→60 and 60→0 respectively. Only page 7 selects
−6 and advances 0→145. In addition to the previous forward and rewind
runs, the probe takes these five pages to timeout, checking both live
slots, second widths 44 or 72 and all 6,000 draw coordinates. The
extra run saw 26 allocations over 17 pages and a 64,000-byte peak.
The same rendering, decoding and button models as Omega VII apply.
This is evidence for the stock script and exclusive playback phase,
with successful loads. It does not establish hardware timing or safe
failure for arbitrary allocator states.

Recheck with `python3 tools/trace_panel_resources.py "$ROM"` and
`python3 tools/trial.py "$ROM" panel_book scroll_panels`.
Both translation units match at ordinary GCC 2.7.2 -O2. Keeping the
left image origin in a local avoids introducing a separate induction
variable. Initializing y before the page switch preserves its spill.

## Opponent camera

[800167D8–80016B10](../src/opponent_camera.c) adds 824 bytes at
GCC 2.7.2 -O2. The process spawned as class 0x51 sets the horizontal
limits to one position. Scale follows half the horizontal separation
shifted right seven, clamped to the launch range. The first scale
decrease switches the easing shift from 4 to 3 and the player-relative
radius shift from 5 to 7. Stage 9 with selector at least 8 applies
another ±0x4C500 clamp. A zero halfword at opponent controller +654
after waiting resets the scale and releases the two flags.

### Lookup precondition

The [earlier trial](https://github.com/smeagol44/MKMSZ-Decomp/pull/122)
lacked evidence for the last lookup. This is the stock contract for
the active fighter phase, with successful setup and allocation.

* All three addresses are built by [8000B8A0](../src/segment_wp_8000b8a0.c).
  Kind 12 supplies 600–750, kinds 11, 27 and 29 supply 512–800,
  and 13, 28 and 19 supply 512–600. Player and secondary launches
  via 80028EAC use kinds 4 and FFFF, and 8002F00C uses 8.
  The alternate 8002F264 calls the nonreturning current exit first.
* For [80071B20](../src/character_spawn.c), the
  [ordinary spawn](../src/segment_wp_800719f0.c) skips occupied
  and queued classes. The slot limit at 800A5F50 starts at two.
  Its four observed direct stores use one (Water and Fire) or two
  (Wind and Earth). The queued 0x71/72 therefore maps to 2/3,
  tightening the general 2–5 normalization in the Randomizer Wiki
  [enemy analysis](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Enemy-Randomization.md).
  The other four references use 0x71 (800658DC, Water 802ECF3C,
  Wind 802ED858) or class 3 with kind 7 (800635F4). Each fighter
  publishes its actor before restart. The player is installed by
  [8002ECF4](../src/segment_wp_8002ecf4.c) in stage setup.
* [Clone](../src/controller.c) inserts the camera directly after
  the fighter with a one-tick wait. Normal dispatch advances to this
  child on the fighter's yield. The class scan excludes the camera
  itself and sees the still-linked fighter or an earlier class 2.
  In particular kind 29 can first insert a class-2 companion that
  inherits the same actor. Selection is **by class priority**, even
  when it differs from the spawning controller.
* No further searches occur. The saved controller is a slot of the
  resident pool. After each wait the halfword test precedes reuse
  of either actor. An active selected slot and live player remain
  required while the health word is nonzero. The explicit removals
  in 8003E5F8 and the [amulet path](../src/special.c) can end the
  camera separately. This does not predict timing, behavior after
  exceptional unlinking or reuse, or prove arbitrary pool states safe.

Run `python3 tools/trace_opponent_camera.py "$ROM"` and
`python3 tools/trial.py "$ROM" opponent_camera segment_wp_8000b8a0`.
The probe checks references and direct store immediates, then follows
the original selector, constructor, restart publication, clone, lookup
and camera code for all seven kinds and both slots. It supplies actors,
models restart boundaries and changes positions at waits. Package and
animation work, audio and context switches are outside the slice.
Both sides of the stage gate give 28 cases and 168 updates. Computed
aliases are outside the store screen. The [constraints](register-constraints.md)
introduce no instructions or incoming state.
