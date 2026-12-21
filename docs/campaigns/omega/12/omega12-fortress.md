# Omega XII · Mirrored Fortress effects

Fortress 802EE990–802EEDD0 adds 1,088 exact bytes. The 5f16fbc
census gives one unshared range and no open edges. Two clone sites
in this bank select it at 802EEEAC and 802F0E00. The first is in
[late setup](../../../../src/n64/overlays/fortress/fortress_wp_802eedd0.c) for selector 9. The
second is in a separate process at 802F0DD8. That process chooses
the X opposite a controller's actor and sets the halfword at
802F1770 to one before yielding. Its later independent actor request
is outside this match.

[This controller](../../../../src/n64/overlays/fortress/fortress_mirror.c) starts two [particle
emitters](omega12-particles.md), with arguments 802F1600 and
802F1680. Neither clone result is dereferenced. The shared word at
+44 controls births. The [amulet boss](../../../../src/n64/overlays/fortress/fortress_boss.c)
suppresses both and sets the stop halfword at 802F1778. The controller
checks this halfword after its 240-tick cooldown before allowing births
again. It leaves both process countdowns alone.

For player actions 302, 303, 305, 307 or 30E hex, either strict window
of radius 0x2100 around ±0x47E00 can trigger the sequence. The forced
case bypasses those tests, uses 802F177C as its signed X and skips
the two player X stores. Both paths switch the player to the
[two-tick wait loop](../../../../src/n64/overlays/fortress/fortress_wp_802ee968.c), request selector
two at opposite X positions and restore the dispatcher. Flag 0x20
is set over the middle two of four twenty-tick waits.

## Unchecked actor result

The [probe](../../../../tools/traces/stages/trace_fortress_mirror.py) seeds controller,
actor, palette and texture pools and uses the original constructor.
[Stage loading](../../../../src/n64/resident/unclassified/8001/fortress_start.c) supplies file 93 for
selector 8, file 6A for selector 9. Both are checked using synthetic
inputs. Only sound, pan and waits are intercepted. No other process
runs during the yields. Inputs with zero or one free actor isolate
the first or second failure. Two permit both requests to succeed.
The values below are hexadecimal.

| Access via controller +6E0 | First effect | Second effect |
|---|---|---|
| Read render halfword at +8C | 802EEBF8 | 802EECB8 |
| Clear bit 1000 and store halfword | 802EEC00 | 802EECC0 |
| Reload actor and read X word at +2C | 802EEC08 | 802EECC8 |

In the writable low-page fixture the seeded render value changes
from 1234 to 0234 and the seeded X reaches the pan call. With read
permission alone the halfword store faults. With neither read nor
write permission the first halfword read faults. The resource base
is still switched at both fault points. Its restore follows the X
load. A successful actor instead retains render value 40 after the
mask. The three [target accesses](../../../../src/n64/include/target_access.h) repeat at
both sites. These results establish instruction behavior under the
test mappings. They give no hardware page mapping or resource bound
for gameplay. The separate owner-clone failure inside the constructor
is described in [Omega XI](../11/omega11-actors.md).

```sh
python3 tools/run_trace.py fortress_mirror "$ROM"
python3 tools/trial.py "$ROM" fortress_mirror fortress_wp_802eedd0 fortress_boss
```
