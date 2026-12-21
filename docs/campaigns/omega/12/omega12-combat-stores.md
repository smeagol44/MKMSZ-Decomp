# Combat clone payloads

Run `python3 tools/run_trace.py combat_stores "$ROM"`. The [probe](../../../../tools/traces/combat/trace_combat_stores.py)
executes stock N64 callers and 8002830C with synthetic pool heads.
Each site gets a slot, an empty head with writable low memory and an
empty head with the low page write-protected. The script checks the
class, callback, store PC, width, value and address order, including
whether an attempted protected write changes memory. Animation, waits
and external services are modeled. No child runs. See the [target
access rules](omega12-low-access.md) for the distinction between an
attempted access and a hardware fault.

## Armed attack at global 80043B18

The [Wiki](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Enemy-Randomization.md)
and [XI selector probe](../11/omega11-decisions.md) establish the firing
family. The five callers at 80043DD4 through 80043E84 pass the animation
index, the table base and the strike selector. All five are run with
the four 40-byte rows indexed by kind 21 through 24. This is a synthetic
cross-product. It does not claim ordinary AI selects all pairs.

The actor kind in the 80043BD4 delay slot follows two offsets into
the inherited part of the 0x806 child. The seven shot parameters and
selector are direct stores. 80043BE0 attempts the first at +680.
The +69C selector precedes +698 in memory order. The parent uses the
row's eighth word for twenty recoil updates. The later branch tests the
saved actor's current kind and the player action **after** recovery.

Kind 24 with player action 0x610 changes the actor base and kind before a
second launch. The 0x207 child inherits the two coordinates, including Y
in the delay slot at 80043D30. The first direct store at 80043D54
targets +684. The floor adjustment at +680 is last. Protection leaves
the preceding actor changes in place and prevents the subsequent
render-bit clear. The test provides an extra slot for the first child
when exercising this site. No general success or gameplay exhaustion
assumption is required. Both allocation results are dead after these
payloads. The [flight child](../01/omega-armed-projectile.md) owns subsequent
projectile behavior.

## Two dispatch-table entries

[The command probe](../../../../tools/traces/combat/trace_contact_commands.py) resolves two
pointer-only entries from the intake census. It runs each table reader
and observes the transfer. Neither extent has shared words or an open
edge. Both bodies are 364 bytes, ending at the next maintained entry.

* **Global 80058A3C.** [XI's reverse query](../11/omega11-collision.md) used
  synthetic dimensions. Here the stock type-12 actor's strike table at
  800AFFE0 has slot 12 pointing at 800B0090. Its reaction pair is 2915
  hex. At the controlled placement X 0 and 5, a non-query call to
  8002BADC takes the unblocked path. Player HP falls from 166 to 126.
  The high byte indexes 800A1190, selecting the pointer at 800A1234.
  The player receives this entry at +8 and +6F0. On dispatch it launches
  **seven** attempts using the live owner at 8003FD30. This is a third
  cold encounter effect, distinct from XI's two snapshot counts. The test
  follows the first particle only. It supplies the strike call and relative
  positions and parks the attacker for that dispatch. Actual AI selection,
  controller availability and long-term owner lifetime remain open.
* **Global 80059750.** The LP record at 800B0F0C matches Down, Back,
  Back + LP in the stock command path. Clock 383 and previous stamp
  64 fail the elapsed-time test. Stamp 63 accepts, charges 96 of 166
  meter and reaches 8003CF8C. Its selector 4 enters 80059690, reading
  800A14F0 and restarting at 80059750. This action updates the stamp
  and passes target links to the class 0x204 child. The velocity argument
  13 to 800321D0 leaves the facing-dependent retreat speed in place.
  The child is observed entering 800598BC. Its complete lifetime is
  outside this test. The initial clock, XP and previous stamp are inputs.

The [store probe](../../../../tools/traces/combat/trace_combat_stores.py) adds twelve controlled
cases for these routines. The first stores are +680 at 80058AE4 and +63C
at 800597E0. The second stores are in the call delay slots at 80058AEC
and 800597F4. Making those slots volatile moves the writes before the
calls and adds a nop. The target-specific delay-slot form is confined to
those sites. The tests cover both input facings, the player identity
branch and both outcomes for low memory. In Unicorn a write hook on a
delay slot can repeat the next PC hook. Narrow the watch to the payload
and count calls at the issuing instructions. The following stubs begin
with writes to disposable caller-saved registers. The full command test
runs independently without these write hooks.

## Actor changes at global 800572C4

The [launch reactions](../01/omega-launch-reactions.md) are among 31 direct
callers of this helper. A kind-2 actor changes to kind 1 using the base
at 801AE46C. A kind-5 actor changes to 26 and takes its base from
801114C0, but the **child** receives the distinct base from 802E7268.
[Water setup](../../../../src/n64/overlays/water/water_setup.c) loads files 8C and 8D into these
last two slots respectively. The actor argument supplies the old kind,
base destination and descriptor destination. The current controller's
actor receives the new kind and supplies coordinates.

The [probe](../../../../tools/traces/combat/trace_combat_stores.py) checks the two 0x207
launches individually. It checks the pre-launch changes, inherited
coordinates, first attempted stores at 80057368 and 80057410 and the
common flag changes only after the stores. The last kind-2 store is
in the jump delay slot at 80057388. The 28 other kinds from 0 to 29
are negative controls. The animation selector is modeled. There is no
claim about the full lifetime of the child at 8005E1FC.
