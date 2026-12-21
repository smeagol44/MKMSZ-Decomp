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
python3 tools/workbench.py check global 80019114 80019228 src/n64/resident/render/scene_model.c --dir build/check-scene-model
```

## 8001D7F0–8001DA98 (680 bytes)

The direct callers include 8001C040 and 80020508. The ordinary
epilogue ends at the matched queue helper 8001DA98. The entry
layout agrees with the matched producer 8001D6EC. A nonzero
argument handles a single entry. Otherwise the helper marks earlier
uploads to the same destination with kind 3 before each pop.
That explicit switch case and masking the high nibble before
shifting reproduced the original switch and register choices.

Kind 1 uses 800202CC for texture flags masked to 80 hex, otherwise
swapping the two nibbles of each byte over count/2 bytes per row.
Kind 2 repacks each color and rechecks the input after storing
before setting the low bit. Both loops retain the live queue bounds.
There are no added capacity or slot checks.

```sh
python3 tools/workbench.py check global 8001D7F0 8001DA98 src/n64/resident/render/upload_drain.c --dir build/check-upload-drain
```

## 8001B57C–8001B928 (940 bytes)

The direct call at 80014240 reaches the no-argument routine and the
ordinary epilogue ends before the independently called 8001B928.
Keep the early stage 5 and 2 checks, as well as the final stage 1
test. The halfword at 802ECE18 selects 2, 25, 26, 27 or 7. Two
four-vertex gradients span X from -160 to 160, each queued with
key 3FF hex. The first extends down from -120 and the other ends at
120. Both inner edges depend on 8009A904, read separately for
each primitive. The matched 8002018C returns the current primitive
pointer and 8001EAE4 links it. The stack array here has four RGB
triples on four-byte strides, with every channel initialized before
read. Each alpha is written directly as 255. Reusing the top Y local
for the second primitive restored the original saved value schedule.

```sh
python3 tools/workbench.py check global 8001B57C 8001B928 src/n64/resident/world/stage_gradients.c --dir build/check-stage-gradients
```
