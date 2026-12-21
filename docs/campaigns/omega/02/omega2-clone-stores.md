# Controller exhaustion and post-clone stores

[Task 13](../../tasks/task13.md) established that 8002830C can return zero. This
follow-up tests what eight callers actually do with that return. All
eight attempt a store using zero as the base. None of these experiments
requires changing an allocator, a caller or the clean ROM.

## Historical evidence

The owner recalls hangs during Sektor missile experiments with depleted
pools and suppression of smoke when the scene was busy. I could corroborate
the custom suppression mechanism. I found no trace that pairs a particular
hang with a stock allocation result, fault address or scheduler state.

The following references are pinned to Randomizer revision 09c96fd6.

* The [allocation map][map] and [effect implementation][fx] identify
  the controller head 80111DC8 and object head 802D0E34. The controller
  allocator at 8002830C and actor allocator at 800245A4 are distinct.
* The [build][build] puts the [smoke threshold][zap] of 16 in a descriptor.
  The [spawn helper][spawn] walks the two lists before requesting a
  process. A missing sixteenth node on either list skips the spawn.
  Sixteen is sufficient to pass the check. The allocation can therefore
  leave fifteen free controllers. A separate test skips writes if the
  allocator returns zero. There is no atomic reservation of both pools.
* The [unit test][test] uses a threshold of three, passing with three
  controllers and suppressing the spawn with two. The [Sektor proof
  history][history] discusses a double trail and a separate texture
  budget. Neither establishes a safe stock process count.

## Reproduce on the original N64 program

Use the research environment from [Task 13](../../tasks/task13.md).

```sh
python3 tools/engine_contracts.py baserom.z64 --skip-census
python3 tools/clone_stores.py baserom.z64
```

Start at each scoped JAL with synthetic caller inputs. Run the original
delay slot, allocator and caller up to the next wait or collision-loop
boundary. The child never executes. Compare the ordered instruction
addresses, four-byte writes, values, inserted link and active count.
The script uses the memory hook to identify each issuing instruction,
including stores in delay slots. The post-exception PC can already
point to the branch destination in the emulator.

| Scope | Caller | JAL | Ordered offsets from result | First store PC |
|---|---|---|---|---|
| Resident | 8002BADC | 8002DC54 | 680, 684, 688 | 8002DC64 |
| Resident | 8002BADC | 8002DF84 | 680, 684, 688 | 8002DF94 |
| Resident | 80044CB4 | 80044D2C | 680 | 80044D44 |
| Resident | 80047E10 | 80047F4C | 684, 688, 680 | 80047F64 |
| Fire | 802EEF98 | 802EF43C | 6E0 | 802EF454 |
| Bridge | 802EE0DC | 802EE3F0 | 6E0 | 802EE408 |
| Bridge | 802EE0DC | 802EE5C0 | 6E0 | 802EE5D4 |
| Bridge | 802EE638 | 802EEA78 | 6E0 | 802EEA90 |

All 24 cases passed with Unicorn 2.1.4. With one node free, the caller
writes into that child. With an empty list and writable low memory,
the same values go to the low addresses shown above. With the first
page write-protected, Unicorn reports a write protection error at the
first attempted store in every row. This last condition is imposed by
the experiment. The probe models neither the real TLB nor the OS
exception handler. It cannot establish a hang or prove these paths
reachable from a particular gameplay state.

## Consequence for review

The stock instructions are consistent with an unchecked failure path.
A source expression such as `child->field` needs a valid object.
Computing a 32-bit unsigned effective address first can reproduce the
low address even on failure. An integer-to-pointer conversion still
cannot make an unmapped store portable or defined by ISO C. Treat any
such reconstruction as a proposed target-specific representation
requiring explicit review against the exact linked code and both
allocation outcomes. Do not infer a nonnull return, insert a new guard
or count the held functions on this evidence alone. A separate issue
arises for code that accesses the current controller's successor
instead of the returned child. Those cases need their own analysis.

[map]: https://github.com/smeagol44/MKMSZ-Randomizer/blob/09c96fd6dbd3e73ce7c227c7ab6708040158d4a9/wiki/Memory-and-Allocation-Map.md#L413
[fx]: https://github.com/smeagol44/MKMSZ-Randomizer/blob/09c96fd6dbd3e73ce7c227c7ab6708040158d4a9/src/mkmszr/fighter_import/effects.py#L43-L47
[build]: https://github.com/smeagol44/MKMSZ-Randomizer/blob/09c96fd6dbd3e73ce7c227c7ab6708040158d4a9/src/mkmszr/fighter_import/sektor_build.py#L525
[zap]: https://github.com/smeagol44/MKMSZ-Randomizer/blob/09c96fd6dbd3e73ce7c227c7ab6708040158d4a9/src/mkmszr/fighter_import/actions/robo_zap.py#L666
[spawn]: https://github.com/smeagol44/MKMSZ-Randomizer/blob/09c96fd6dbd3e73ce7c227c7ab6708040158d4a9/src/mkmszr/fighter_import/effects.py#L514-L564
[test]: https://github.com/smeagol44/MKMSZ-Randomizer/blob/09c96fd6dbd3e73ce7c227c7ab6708040158d4a9/tests/test_fighter_import_effects.py#L146-L185
[history]: https://github.com/smeagol44/MKMSZ-Randomizer/blob/09c96fd6dbd3e73ce7c227c7ab6708040158d4a9/wiki/Sektor-Takeover-Proof-History.md#L2416
