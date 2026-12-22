# Ice Clone contact at global 80059D6C

[Implementation](../../../../src/n64/resident/combat/ice_clone_contact.c) ·
[prior trial](../../../../experiments/omega12/global_80059D6C.c) ·
[original contact tests](../12/omega12-contact.md#a-separate-contact-test-for-ice-clone) ·
[actor lifetime](../13/omega13-ice.md)

## Boundary and caller contract

The 644 bytes end at 80059FF0 exclusive. The preceding oscillation
helper ends at the entry and the next independently matched body
starts at the end. The three direct calls at 80059AC8, 80059CC4 and
80059D0C come from the [moving clone](../../../../src/n64/resident/actors/effect_processes.c)
and [oscillation](../../../../src/n64/resident/unclassified/8005/segment_wp_80059c80.c).
They consume the low half of v0, with 0x8000 selecting 80059BEC.
The no-argument interface and numeric name preserve both call sites'
existing declarations. There is no cross-platform symbol claim.

The body samples four fixed-point bounds, doubles the height and
expands right before computing the left adjustment. It checks classes
2 through 5, skipping absent, action 0x502 and zero-health targets.
Equality counts on all four edges. The first overlap returns 0x8000,
including kind 29 without a reaction. With ordinary kinds the player
receives the links, while the current controller's +63C supplies the
input map actor. The second kind test reloads after the reaction call.
With no eligible overlap it returns 0x4000.

## Why the last two words changed

GCC 2.7.2, standard project -O2 profile, GNU assembler 2.6. With
separate addressable edges the bottom reload used v1. Forcing a3
displaced the temporary used for **both** earlier signed divisions.
The private global allocation dump showed register 7 chosen for the
HI transfers, changing to 8 with the binding. Give bottom and right
one aligned two-word local instead. The union's long long member sets
the allocation shape and is never read. SP+10 and SP+14 hold the pair.
The bottom reload at 80059EB8 and comparison at 80059EBC now use a3
while both MFHI results stay in a3. This is a local compiler choice.

Dropping the initial bottom lifetime input changed four instructions.
Removing the upper and left input pair changed six, and removing the
last bottom input changed seven. The new source drops the old top,
bottom and target bindings and the memory constraint. It retains the
four listed registers and only initialized empty inputs. The measured
census change moves one direct root and 644 bytes to confirmed, with
no new address extent, vector, SDK bytes or changed flow edges.

## Three guest writes for independent review

Kind 12 requests sound 0x145 then a class 0x28 controller for
8003FDD0. The three volatile word accesses use the existing
[guest address rules](../12/omega12-low-access.md).

| Store PC | Offset | Value |
|---|---|---|
| 80059F8C | +680 | 8 |
| 80059F94 | +688 | −0xA00 |
| 80059F98 | +684 | Current clone controller after allocation |

No store is in a delay slot. The body returns without reading the
allocation again. [Combat stores](../../../../tools/traces/combat/trace_combat_stores.py)
checks the call sequence, issuing PCs, widths, values and ordering.
One free controller receives all three words. A writable empty fixture
receives them at 680, 688 and 684 hex. A protected empty fixture stops
at 80059F8C before changing the first word. These models imply no
hardware mapping, fault disposition or natural exhaustion.

[Ice slots](../../../../tools/traces/combat/trace_ice_slots.py) follows the success path
through the stock dispatcher. Early and late contacts run the emitter
on the contact pass, before removal two passes later. Moving the target
out of reach through expiry yields no emitter. Particle coordinates
remain fixed while forced slot reuse changes the facing source. No
owner guarantee beyond the observed sampling point is needed by the
contact routine. See [the distinct query case](queries.md) for a
producer whose position and facing come from different actors.

```sh
python3 tools/trial.py "$ROM" ice_clone_contact
python3 tools/run_trace.py combat_stores "$ROM"
python3 tools/run_trace.py ice_slots "$ROM"
make target-access ROM="$ROM" PS1="$PS1_ZIP"
```
