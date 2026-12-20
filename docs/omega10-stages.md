# Omega X stage evidence

## Four independent boundaries

The pre-campaign census at `ccd6925` gives four closed, unshared
`after_return` ranges. None has an external transfer into its interior or
a second interior census root (`tools/held_boundaries.report` with those
four rows). That establishes the extent only. For independent entry
evidence we used the [cross-build criterion](task8c-handoff.md#evidence-standard-used)
and authenticated the SLUS-00476 USA overlay images against the checked-in
[manifest](../ps1/ghidra/manifest.json). The PS1 addresses below are
scoped to their respective images. The names are descriptive.

| Bank | N64 interval, exclusive end | PS1 interval, exclusive end | N64 bytes |
|---|---|---|---:|
| Earth | 802F3F6C–802F4010 | 801383D8–8013847C | 164 |
| Earth | 802F535C–802F54D8 | 801397A8–80139930 | 380 |
| Fortress | 802EFD2C–802EFD98 | 80134274–801342EC | 108 |
| Fortress | 802EFD98–802EFDA8 | 801342EC–801342FC | 16 |

The [paired probes](../tools/stage_peers.py) execute the originals from
each proposed entry, with independent endianness, globals, call targets
and controller offsets. The leaves run to return. The processes stop on
entry to the exit routine. Lookups, clones, palette calls and waits are
modeled, except for a separate real N64 palette exhaustion test. These
comparisons support bank attribution and function boundaries. They leave
the reachability of particular game states open.

### Earth

[802F3F6C](../src/earth_slots.c) sits between the two previously matched
[floor and platform reactions](omega-earth-transitions.md). PS1 Earth
has the same 0x20 frame, three-class search, mask, exit inside and
outside the loop, and unusual inherited words. Both use 0x21 + i in
the actor slot and 0xFFDCC000 at controller +714 or PS1 +414. The
probe varies the first vacant class, including none. A clone returning
zero receives no store. The related resident [slot probe](../src/slot_probe.c)
also sends the number in the actor slot to [8002F264](../src/actor_spawn.c).
That target immediately exits the current process. No live launcher
of the Earth routine is established, and we assign no spawn outcome.
The complete same-bank PS1 counterpart supplies the independent boundary.

[802F535C](../src/earth_palette.c) lies between Earth key and type-8 award
callbacks on both ports. The N64 [reaction](../src/segment_wp_8004e12c.c)
at 8004E12C and PS1 resident 8005870C–44 both play 0xC7 and request
a class 0x15 clone with count 3 and the current actor. PS1's entry pair
at 80058730/34 constructs 801397A8. The N64 address 802F535C is inside
the unrelated matched Wind function 802F5290. Both Earth implementations
use offsets 0x4488 and 0x450C in that order, then a three-wait cycle.
The probe checks negative, zero, one and three cycles, restored selector
and translated active value. The stage provenance of every possible
strike record in the [earlier question](task8c-handoff.md) is still open.

The N64 selector is signed. As in [Water](../src/water_palette.c), the
saved selector belongs to the supplied live actor and must address a
valid handle. The [handle view](../src/palette_slots.h) starts at
80290600, 128 records before 80290A00. Dynamic IDs 0x140 through 0x23F
map into the same allocation. With empty cache and all dynamic handles
busy, the final comparison at 8001C868 leaves zero in v0. The error
wrapper at 80003138 and empty 80017F68 preserve that value. The
[stock acquisition](../src/resources.c) probe returns zero. The separate
zero-ID caller probe checks the resulting selector -128 against handle
zero and preserves both release calls. Neither probe establishes that
normal gameplay exhausts the cache. A literal handle base lets GCC fold
the bias and use the underlying handle array. Indexing `handles` through
the linker symbol inserts four extra words. No negative array index or
assumed negative failure sentinel is needed.

### Fortress

The [earlier hold](omega7-earth.md#held--fortress-802efd2c802efd98--108-bytes)
depended on proving the active bank solely through enemy producers.
Both ports instead supply a distinct pair of adjacent leaves immediately
before the three-encounter process. The nonzero-stage resident path at
80056AF8 calls the first. PS1 8006181C calls its Fortress counterpart
after the same stage split. Each writes 128 and 64 at +570/+574 and
positions trigger 23 using the same signed shifts, bit 0x10 and ±58.
The [maintained uppercut](omega2-earth.md#resident-80056780) calls the
second at 80056988. PS1 800616A0 likewise calls 801342EC, clearing one
byte. The probes cover both facings and preserve neighboring bytes.
The specific meaning of the cleared flag and non-stream actor producers
remain unresolved. The resident relocations remain neutral. The
[trigger base](../src/fortress_death_trigger.c) binding to v1 is
initialized. Removing it exchanges v1 and a0 over twelve words.

Wind 802F2CAC also has a PS1 counterpart between analogous neighbors at
801374E0. Both are bare returns and neither gave an independent caller
or a return contract. This remains in assembly.

### Reproduction

```sh
python3 tools/stage_peers.py "$ROM" "$PS1_ZIP"
python3 tools/trial.py "$ROM" earth_slots earth_palette fortress_death_trigger \
    earth_omega_802f3c74 earth_omega_802f4010 awards actor_spawn slot_probe \
    segment_wp_8004e12c uppercut_particles fortress_lifts fortress_encounters resources
python3 tools/register_constraints.py
```
