# Omega rendering work

Static findings on USA Rev. 0, GCC 2.7.2 at -O2. Upper bounds are
exclusive. All functions here belong to the global code segment.

## 80019114–80019228 (276 bytes)

80018534 passes the current actor in a0 on the path with render bit
80 hex set and +0x8E zero. The single closed range returns before
the direct callee 80019228. This view of actor +0x98 has a count at
zero and a transform at +0x18. For nonempty models the routine tests
translated X and Y in the inclusive range -8500 to 8500 and checks
8009A924. The call at 80019200 passes 6 and zero along with the
model. 80019228 checks its third argument before indexed use.
800710F0 reads the 3×3 matrix while 80071088 reads the vector at
+0x14 of the transform. Keeping the input vector at 800B7598 as a
three-word array reproduced the original load and store order.

```sh
python3 tools/workbench.py check global 80019114 80019228 src/scene_model.c --dir build/check-scene-model
```
