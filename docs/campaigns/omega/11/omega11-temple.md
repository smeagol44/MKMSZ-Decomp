# Omega XI — Temple opening

[802EDA3C](../../../../src/n64/overlays/temple/temple_intro.c) is a second class 0x15 process after
the scripted leap, 880 exact bytes. The name is descriptive. The
[Temple Wiki](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Catalog-Temple.md#intro-audio-sequence)
identifies the line pair and laugh. One address needs correction. At
802EDB68/6C the upper half is 800A and the load displacement A8A4 is
signed (−575C). The selector is **8009A8A4**. When seeded oppositely,
800AA8A4 has no effect. In the cold trace it remained 753F while the
real selector advanced from zero to one.

## Actor availability at the delayed request

* [Stage start](../../../../src/n64/resident/world/stage_start.c) 8000E0E0 takes this path only
  from selector zero. It changes to one, sets 802C1A8C and the input
  lock 800EEC1C, and calls 8000D080 after the panel. The [pool
  reset](../../../../src/n64/resident/actors/segment_wp_80024520.c) links the first 79 records
  through the 80th. No assumption about the old final link is needed.
  The loader takes two background actors and one player, then requests
  [802EDF2C](../../../../src/n64/overlays/temple/temple_segment.c) before the layer and stage
  children. One more actor goes to [the layer](../../../../src/n64/resident/render/segment_wp_80063e90.c).
* [Setup](../../../../src/n64/overlays/temple/temple_setup.c) permits four or seven pickups with one
  actor per record, one map actor and one moving record (800369A0).
  File 63 produces just one ten-frame texture cycle. The frame count
  occupies the actor slot as an integer. The [jump action](../../../../src/n64/overlays/temple/temple_wp_802eddac.c)
  requests 80039564 with 802F19DC. Its allocation at 8003985C is
  outside the particle loop. The three callbacks at +74..7C are
  8003A2F0, 8003A4B8 and [802F174C](../../../../src/n64/overlays/temple/temple_wp_802f174c.c).
  Charge one actor even if this child has already finished.
* 802EDF2C sets X = −8187, Y = −80 and flag 8000 before waiting 60
  and installing the jump. [Stage contact](../../../../src/n64/resident/combat/stage_collision.c)
  skips wall correction and adds twice 7851 to the initial phase −B47AE
  each step. [Airborne motion](../../../../src/n64/resident/actors/reaction_motion.c) uses the
  locked input map and speed D28F5. [Integration](../../../../src/n64/resident/render/actor_update.c)
  reaches ground level on advance 26, at X = −7161. Allow another
  advance to −7122. The landing clears motion. The new child waits
  60 before requesting its actor.
* Within X −8200..−7000, Y −400..112 the only initially active
  [trigger routes](../../../../src/n64/overlays/temple/temple_zones.c) are 3 and 5, camera and layer
  controls. No pickup is close. The nearest gate is at −5739 and
  the nearest column at −2432. [Gate initialization](../../../../src/n64/overlays/temple/temple_gates.c)
  clears 802C1140, blocking the group at **positive** 7762. The
  [enemy loop](../../../../src/n64/resident/actors/enemy_commands.c) waits before scanning and
  compares against the positive view offset. No ungated command falls
  within the opening view plus its 1000-unit margin. The gate monitor
  request precedes the enemy request with no intervening yield or
  controller release. An exhausted list cannot drop just the former.
* [80017024](../../../../src/n64/resident/world/segment_wp_80017024.c) retains 800EEC1C even
  when mode becomes two. This suppresses [action requests](../../../../src/n64/resident/platform/input_history.c)
  through the allocation and [holds the player](../../../../src/n64/resident/actors/actor_transitions.c).
  Inventory can still open on action 303. At 80073588 it detaches
  the active list and later restores it before rejoining. Pause and
  inventory do not start another opening sequence. Quitting discards
  the old path.

This charges **14 actors** before the unguarded selector call on
the intact opening path. Losing controller capacity can omit requests.
The calculation is local to this script and provides no guarantee
for arbitrary gameplay or damaged lists. The selector writes +6E0
even on failure. Forcing a full actor pool gives a zero store base
at 802EDAE0.

## Independent checks

Run `python3 tools/run_trace.py temple_intro "$ROM"` for the stock record
checks, four complete slices and the forced-full stop. These use real
selector, animation, palette bookkeeping, list and arena operations.
Waits, upload drain, interrupt control, pan, random draw and sound
outputs are intercepted. The script supplies 255 then 256 at the final
camera wait. Tag 3 uses the 20-byte block at 802F1AC0. Removal changes
the first link and no allocation intervenes before the palette read.
The payload saved by 800395F0 is rewound by subtraction. If the earlier
particle clone fails there is no demonstrated fresh payload guarantee.
The C preserves the unconditional numeric rewind.

Separate Mupen64Plus-Next runs on the unmodified game used 1000 idle
VIs, Start for five, 35 idle, Start for five and neutral input. Count
from VI one. Follow the free links at 802D0E34, subtracting their count
from 80. At VI 1820 ten actors were in use. Mode two began at 1854.
The particle actor raised occupancy to eleven at 1864 and left at 1928.
The intro actor ran from 1956 to 2202. The line advanced at 2016.
The lock cleared and arena cursor 80111ECC returned to 80275218 at
2266. Pressing Z for five VIs after VI 1920 and again after 1965
opened and closed inventory. The intro actor appeared at 2004 with
unchanged occupancy. Timing is illustrative and core-dependent.
