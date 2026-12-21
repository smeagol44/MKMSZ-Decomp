# Omega · Camera shake process

Resident 80037A24–80037C80 adds 604 bytes. The b2a03e3 range is
contiguous and unshared, with no external interior edges or unresolved
transfers. Maintained wrappers call it at 80037C88 with level 1 and
at 80037CB8 with the controller's +0x718 word. The latter also writes
one to +0x6E0 in the delay slot. The process uses that word for ticks
and +0x714 for rounds. It does not dereference the actor slot.

The camera-shake entry in the [Function Registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md)
identifies 8009FC14 as 16 signed pairs and 8009A928 and 8009A92C as
vertical and horizontal offsets. The pair array ends exactly at
8009FC54. The level comparison there occurs on every pair, so an
intervening process can suppress writes. Even a suppressed pair
advances the cursor and waits. Only the owner clears the offsets.
The initial eight-argument call is preserved without assuming a
particular peripheral.

Reading two indexed halfwords with separate postincrements recovers
both the loop-invariant table base and the independent step counter
in GCC 2.7.2. A separate pointer advanced manually did not. Expanding
the positive and negative arms of both pulse clamps separately also
retains the original repeated signed tests.

```sh
make census
python3 tools/workbench.py check global 80037A24 80037C80 src/n64/resident/world/shake_process.c --dir build/check-37A24
```
