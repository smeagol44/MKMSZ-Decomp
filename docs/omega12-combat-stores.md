# Combat clone payloads

Run `python3 tools/trace_combat_stores.py "$ROM"`. The [probe](../tools/trace_combat_stores.py)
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
and [XI selector probe](omega11-decisions.md) establish the firing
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
payloads. The [flight child](omega-armed-projectile.md) owns subsequent
projectile behavior.
