# Omega VII · Scene traversal

[80019C24–8001A3B0](../../../../src/n64/resident/render/scene_tree.c) adds 1,932 resident bytes at
GCC 2.7.2 -O2. The [actor loop](../../../../src/n64/resident/render/actor_update.c) calls at 80018524
with the actor in a0 and uses no result. Its scene path requires
render bit 0x80, a nonzero +0x8E and clear flag 0x20. The single closed
range returns at 8001A3A8 with its delay slot at 8001A3AC. The next entry
has five direct calls from this range, starting at 8001A18C.

The Randomizer Wiki's Function Registry and Data Structures and Encodings
describe the scene tree. The N64 code establishes the data flow.

* The [parser](../../../../src/n64/resident/render/scene_parser.c) publishes a tree at 802E6E40,
  72-byte objects and paired arrays of vertex pointers and counts.
  The normal and two auxiliary actor paths use different pairs.
  The actor stores the object array at +0x7C and tree at +0x98. See
  [Bridge](../../../../src/n64/resident/world/stage_start_w1.c) for all three paths.
* All 15 direct parser calls use constant file IDs, including alternative
  loads in [stage_start](../../../../src/n64/resident/world/stage_start.c),
  [fortress_start](../../../../src/n64/resident/unclassified/8001/fortress_start.c) and the extra scene in
  [8006F870](../../../../src/n64/resident/render/segment_wp_8006f870.c). The 17 distinct stock inputs
  have depths 2, 4, 7, 8, 10 or 12. Both depth and depth minus one are
  valid 32-bit shift counts. Both axis spans fit in a signed word and
  every split narrows or retains each interval.
* [The checker](../../../../tools/scene_leaves.py) reproduces the parser's frame,
  face and extra strides, then checks every packed leaf. It found
  239,524 object references including repeats and at most 112 per leaf.
  Some empty leaves carry offsets beyond the file. The target computes
  a 32-bit address without reading through it. The mark window has a
  byte index and a rounded word clear. No guard was added.
* Objects with the same face pointer are processed together. The
  +0x18 transform has its translation at +0x2C. The scaled path uses
  signed halfwords at actor +0x88 and +0x8A, reusing Y for Z.
  The memory clobber keeps two halfword clears before the flag reload.
  Reading the tree through the actor in the loop condition retains the
  stock depth register copy without a hard binding.
* 8001A3B0 consumes the six-byte vertex list in a0 and signed count in
  a1, returning a bump payload in v0. 8001ACF4 and 8001B1CC consume
  the object, shift, tile base and payload in a0–a3. Both index
  ten-byte projected records. Their results are unused. All three
  callees remain in assembly and receive no matching credit.

## Preserved register state

8001A28C branches straight to 8001A33C when the alternate path has
a zero halfword at 8009F71C. The [arena rewind](../../../../src/n64/resident/world/arena.c)
still consumes s2 and stores its bits minus eight. Each projection
replaces s2. A skip before any projection keeps the entry value.
The caller saves s2 at sp+0xB0 and can carry either its incoming bits
or a previous sprite calculation around the actor loop. The callee
saves s2 at sp+0x58 and never changes it during tree descent. An
empty output constraint captures those bits before any projection.
This preserves the observed instruction paths without assigning a
meaning or initial value to s2. The file checks do not prove runtime
reachability of the skip or validate mutated memory.

```sh
python3 tools/scene_leaves.py "$ROM"
python3 tools/trial.py "$ROM" scene_tree actor_update scene_parser
python3 tools/register_constraints.py
```
