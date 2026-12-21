# Omega II · Optional audio delay path

These five resident intervals from the 98372be census each have a
direct call, a return with delay slot and no shared bytes or open
edges. They are local audio library reconstructions. The N64
[boot caller](../../../../src/n64/resident/unclassified/8000/segment_wp_800012ec.c) selects mode zero.
The optional nonzero-mode route is present in stock code. No claim
of runtime use is made.

| Entry | End exclusive | Bytes | Incoming call | Operation |
|---|---|---:|---|---|
| 800926F4 | 8009290C | 536 | 800922F4 | Compute source span with optional variable rate |
| 8009290C | 80092A7C | 368 | 800922D0, 80092814 | Load ring data in one or two parts |
| 80092A7C | 80092BEC | 368 | 80092238, 80092354 | Save to the ring |
| 80092BEC | 80092C88 | 156 | 800923C8 | Emit coefficient and state commands |
| 80092C88 | 80092D14 | 140 | 8009274C | Advance the phase and return a scaled triangular value |

The nonzero-mode branch at 80088F7C calls 80089B20 with index
zero. 80089B60 calls 8008FC24 on the +20 subobject. Its store to +4
installs 80092140. 80089B8C appends this object to the type 7
bus. The pull through 80091DE0 can therefore reach 80092140 on
that route. The section stride is 0x28 at 80092268. Within 8008FC24
the optional +24 rate object has size 0x34. The +20 coefficient
object has size 0x30, with its separate state pointer at +28. The
branch at 800923B4 tests this object before 80092BEC.

Keep address arithmetic in words until the virtual-to-physical
conversion. This permits a cursor before the ring start. Add one
ring length on that path. Split only if the request ends strictly
past the ring end. Both split paths append the final size command
but the single-part save omits it. In 800926F4 preserve the signed
shift of the alignment, truncation at a scale of 32768, fractional
carry and position correction. A rate-enabled section expects a
nonzero span. The double constants at 800B40E0 are 1, 2, 4 and 1.
The phase update uses strict comparison and subtracts four just
once. It stores the phase before and after this test.

```sh
make census
for addr in 800926F4 8009290C 80092A7C 80092BEC 80092C88
do
    python3 tools/trial.py baserom.z64 audio_$addr
done
```
