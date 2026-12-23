# Omega · Armed projectile process

Global 80043EB0–800443B0 adds 1,280 relocated bytes. The b2a03e3
census has a single range with no shared bytes, open edges or external
entries to its interior. GCC 2.7.2 -O2, no bindings. Static evidence only.

The [Function Registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md)
identifies the ranged action and child. Calls at 80043DE8, 80043E14,
80043E40, 80043E6C and 80043E98 target the resident parent 80043B18.
The parent sets a0 to 0x806 in the animation loop branch delay slot,
loads 80043EB0 into a1, then calls the clone allocator at 80043BD0.
The child inherits +0x6FC in that call (actor type written in the
delay slot). On successful allocation the parent copies seven words from
the 0x28-byte shot record to +0x680 through +0x698 and writes the strike
selector at +0x69C. The parent’s unchecked clone stores stay in assembly.

The two class-0x15 launches at 80044070 and 80044110 use shared effect
parameters and discard both results. The latter uses the same callback
view as segment_wp_80044964.c. Although Earth also calls 80061220 with
a value in a0, 8006122C overwrites it before use. The effect receives
its inputs through the controller and globals. The caller must save Z
before computing X, preserve the old Y displacement in 802E7E08, and
then pass Y and Z through the controller. That ordering reproduces the
three separate actor reloads. The palette offset lookup uses 800A0FC0
plus four times the actor type. Nonzero dimensions of 90 by 90 require
the texture slot write in 80046F74, reached via 80047160, on the path
returning to flight.

The visible shot checks the strike at most twice between animation
advances. Contact takes the impact sequence. The byte at 800A0320 and
the margin check can instead end the loop without impact. Both paths
release the texture and remove the actor.

```sh
make census
python3 tools/workbench.py check global 80043EB0 800443B0 src/n64/resident/combat/enemy_ground_specials.c --dir build/check-43E
```
