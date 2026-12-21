# Omega XII — Earth action contracts

## The player burst is a single unchecked store

The matched [platform process](../src/earth_b.c) selects the crush
action on frame 31 after the inner horizontal and vertical tests.
At 802F2EA8 it calls [install_action](../src/actors.c) with the
Earth entry 802F1BF4. The delay slot passes the current floor height
in player-controller +700. The [texture cycle](../src/earth_omega_802f4aa4.c)
selects 802F4478 through 802F4FB8 after excluding the five named
floor IDs. Both installation sites load the **player** controller
at 802C1AC0. This resolves the address-only census entries within
the Earth bank. Each range is closed, unshared, has no external
transfer to its interior, and ends with a single return before a
matched successor.

| Earth action | Clone site | Store PC | Length |
|---|---|---|---:|
| [Crush and debris](../src/earth_crush.c) | 802F1CB4 | 802F1CD4 | 740 |
| [Floor drop](../src/earth_floor_drop.c) | 802F4968 | 802F4978 | 1,372 |

Both issue the same 32-bit store of the current player actor address
at the class-15 hex clone result plus 6E0, without testing it. Neither
uses the result again. As in the [target review](omega12-low-access.md),
the addition is on unsigned words. The one volatile store preserves
the submitted address and value, including address 000006E0 on
exhaustion. No allocation reserve, low mapping, exception or ordinary
exhaustion is assumed. This contract is specific to the N64 toolchain.

* The crush request passes count 25, a horizontal interval widened
  by 5000 hex on each side and two heights relative to +700. Its
  store precedes action 502 hex, health zero and the DEADBEEF word.
  The floor search uses zero width. A miss selects the player's floor.
  Five more [debris processes](../src/debris_processes.c) are attempted
  before the 60-tick wait. These later results are ignored. Keeping
  locals for the player and current controller after the burst call
  retains both loads before the store.
* The floor drop sets the action and health first. It clamps predicted
  X on crossing, redirects the camera to the height of floor 20 and
  follows a second fall to −40000. The repeated left and right calls
  measure the burst interval. A positive palette result selects slot
  eight from the pickup resource. Otherwise the action uses secondary
  animation eight plus 1C hex. It requests the burst only on the
  first of 32 one-tick waits. Keep the two facing branches when
  positioning X. A conditional expression loses two words.

[The probe](../tools/trace_earth_actions.py) starts each action at its
entry with synthetic bounds and player state. The original initialization
loop and allocator populate the list. Two player addresses distinguish
the values written. For each, one spare at the measured request,
zero with a writable first page, and zero with a protected first page
check the issuing PC, width, value, list insertion, count and relative
health-store order. One crush test starts with one free slot but enables
the [pulse process](../src/controller_io.c). The real pulse allocation
consumes it **before** the burst. The exit of the installing controller
alone cannot prove capacity. The floor test supplies Y travel at two
waits and drives both palette routes. Sound, animation advancement,
palette acquisition and concurrent scheduling are outside this test.
The probe stops at 80035578 on completed trials. It makes no claim
about the later burst children.

```sh
python3 tools/trace_low_access.py "$ROM"
python3 tools/trace_earth_actions.py "$ROM"
python3 tools/trial.py "$ROM" earth_crush earth_floor_drop earth_b earth_omega_802f4aa4
```
