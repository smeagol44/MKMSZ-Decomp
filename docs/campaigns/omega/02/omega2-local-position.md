# Omega II · Actor-relative position

The 98372be census gives resident 80031208–80031394 a single
closed 396-byte interval, zero shared bytes and 13 direct calls.
The return and its delay slot close the interval.

The MKMSZ-Randomizer Wiki Function Registry and Player Actions and
Special Moves describe the facing adjustment and the two paths.
In the stock US image the instruction at 8004AFF8 **loads** the actor
from controller +0x648. The jal follows at 8004B000. The caller
sign-extends both offsets. The maintained callers still emit the
same instructions after aligning the declarations on word parameters.
The path branch in the callee shifts both incoming words without
narrowing. Only the vector passed to 80070ECC stores halfwords.

The routine temporarily negates the orientation halfword and sets
translation to zero before loading the transform. With a nonzero
path number at +0xDC, the segment byte at +0xE1 selects the scale
at table + path × 0x270 + segment × 4 − 0xDC. Register a1 is bound
to the scaled step. Preserve the low product word before shifting
logically and adding to +0xE0. This is register-constrained C.
Without a path, keep all three shifted outputs and the unused third
argument to [80070ECC](../../../../src/n64/resident/math/transform_current_point.c).

```sh
make census
for unit in local_position effect_processes process_launch segment_8003 segment_8004_w3 segment_wp_8003cff4
do
    python3 tools/trial.py baserom.z64 "$unit"
done
```
