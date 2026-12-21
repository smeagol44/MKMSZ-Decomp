# Omega VII · Actor strip path

[80018CBC–80019114](../../../../src/n64/resident/render/actor_strip.c) adds 1,112 resident bytes at
GCC 2.7.2 -O2 with no register bindings. The matched [actor loop](../../../../src/n64/resident/render/actor_update.c)
branches on the halfword at +8 equalling 2 and passes the current actor
in a0 at 800184F0. It consumes no result. Both neighbors, 80017F80 and
80019114, already match. The census reports one closed, unshared range.

* The +0x98 pointer supplies the three offsets, count, signed layer and
  eight-byte point records. The last-point addressing uses count minus
  one. This is a partial view with a GNU trailing array. The target
  presupposes a valid point list, with no new check here.
* The projected screen word from [80070FD0](../../../../src/n64/resident/math/matrix_ops.c)
  places Y high and X low. The halfword view is big-endian. Projection
  tests Y only after passing X, then checks clipping. The unused scratch
  pointer to 80070FD0 is never read. Both calls of 80070ECC consume the
  same three input components and ignore a2. The stack arrays retain
  spare space to match the stock offsets.
* 80070828 may skip writing a zero-length result. The caller replaces
  all three components regardless, so the step always uses a vertical
  vector. The height difference of signed halfwords is at most 65,535.
  The 32-unit iteration and the 8-unit sampling offset keep both 12-bit
  fixed-point products within signed range. Even the rejected projection
  advances the sample point.
* The four independent RGB triples pass through [8002019C](../../../../src/n64/resident/render/color_scale.c),
  which never consumes their unused fourth bytes. The quad uses the
  existing draw cursor and 8001EAE4 submission path with depth capped
  at 31. This is static N64 evidence. It establishes no host layout.

```sh
python3 tools/trial.py "$ROM" actor_strip actor_update
```
