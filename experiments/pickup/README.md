# Native pickup prediction

Run from the repository root on Linux x86-64 with Python 3.11+ and GCC.

```sh
make pickup-predict
make pickup-predict PICKUP_CC=clang
make pickup-predict PICKUP_CC="gcc -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie"
PYTHONPATH=tools python3 -m unittest discover -s tests -p test_pickup_replay.py
```

No console inputs or period compilers are required. This is a bounded
interaction experiment. The [design](plan.md) defines its inputs. It is
independent of the reserved PC build goal.

[The driver](../../tools/pickup_replay.py) compiles a temporary native
executable. A new process runs each synthetic world. The program receives
only a family, two small distinct arguments and an initial occupancy.
It has no file reader. The three families, six ordered pairs from 0 to 2
and three occupancies yield 54 trajectories. The driver runs every case
before saving one canonical JSON bundle under build/pickup-replay. Its
name is the SHA-256 of its contents. Only the synthetic output is saved.

### Source boundary

- The temporary include takes the batch declaration and the complete
  manager implementation from [manager.c](../../src/n64/resident/inventory/manager.c). One
  stream-address conversion uses the descriptor's byte offset directly.
  The decision loop from the first scan through resumption is unchanged.
  The host defines separate typed objects. No target layout assertion
  changes. No console pointer is converted to a host pointer.
- The driver selects the two list operations and fixed bounds from
  [actors.c](../../src/n64/resident/mixed/actors.c), and the Bridge, Wind and Temple callbacks
  from [awards.c](../../src/n64/multi_scope/awards.c). The insertion into the actor list
  is maintained **nonmatching** C. Its N64 build still uses assembly.
  The other selected functions match. Pointers in the two synthetic
  records resolve to wrappers in the selected family.
- [host.c](host.c) includes [inventory.c](../../src/n64/resident/inventory/inventory.c) directly,
  renaming the insertion function to observe entry before the write.
  The host logs the callback actually entered and the current actor.
  Both lanes use the same callback within a family. A separate synthetic
  check gives them distinct wrappers and requires B then A.
- The adapter positions the player and supplies a button level. The
  manager tests contact and posts the action. The driver acknowledges
  the installed entry for one interval and returns to idle. It supplies
  successful resources, a visible camera result and no animation work.
  There is no stage loader, player animation, device output or save system.

Each observation includes the manager step, event, up to three arguments,
action, request, record flags, ordered active and free lists, actor phases,
script bits, stage selector and all ten inventory words. In list encodings
1 denotes A and 2 denotes B, so 12 is A followed by B. Event lane indices
are zero-based. The run must reach all thirteen waits. A disabled rescan
guard in a second temporary executable must produce an extra scan of B
at step 4. The clean executable must then reproduce its original result.
