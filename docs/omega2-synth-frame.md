# Omega II · Synthesizer construction and frame builder

These are local reconstructions from resident stock USA Rev 0 text.
The diagnostic references at 800B3D90 and 800B3D94, the queue and
filter interfaces and the MKMSZ-Randomizer Wiki *Function Registry*
entry for 8008910C suggest audio library provenance. No library
release identification is asserted. The implementations and the
[lists](omega2-synth.md) and [updates](omega2-synth-updates.md)
use no external SDK code.

Each row has a direct call in the 98372be census. Extents are
exclusive at the end and include the return delay slot. None overlap.
Only the three indirect calls in 8008910C needed additional targets.

| Entry | End | Bytes | Incoming call | Operation |
|---|---|---:|---|---|
| 80088E40 | 8008910C | 716 | 80088D18 | Initialize the filter graph, voice lists and update pool |
| 8008910C | 800892BC | 432 | 8007D55C | Advance the player clock and build commands |
| 80089428 | 800894D0 | 168 | 8008916C and 800891CC | Select the minimum signed sample difference |
| 80089B20 | 80089BB4 | 148 | 80088F7C | Configure the optional subobject at +20 in a 0x4C record |

## Cold-boot allocation bound

Extend the [audio boot bound](omega2-audio-boot.md) through the
sole route from 800012EC. 8007DC28 reads 24 and 48 at 800A800C
and 800A8010. The increments of 8 and 24 and mask 0x16B in the
boot caller give 32 voices and 72 updates. Config +14 is zero, so
8007CCEC selects mode zero. Consequently the optional 80089B20 call
with index zero is present in text but bypassed at stock boot.

The direct requests of 80088E40 include one output filter, one
0x4C block, two tables of pointers, a 0x20 block and both pools.
Within each iteration the two calls in 80090174 request 32 bytes
each, 80090224 requests 32 and 800900BC requests 80. The DMA factory
initializes the existing lists. These requests all fit before any
bank load. Keep the original absence of allocation tests.

```python
requests = [28, 76, 32*4, 32, 32*4, 32*0xDC] + 32*[32, 32, 32, 80] + [72*0x1C]
assert 0x2B5D0 + sum((n + 15) & ~15 for n in requests) == 0x2F0C0 < 0x9C400
```

## Frame and selection paths

8007D9E0 registers 8007DA34 at player +8. The call at 800891A4
passes the player itself and returns 8333 after tick service. The
supported boot output rates give 184 samples via 80089394. The
frame builder returns early on an empty list. Registration sets the
player sample to the synth sample. The only other selection occurs
after adding 184 when the prior difference was below the incoming
signed halfword frame length. At frame end the synth advances by
that length. Thus the selected signed difference stays far below
0x7FFFFFFF even at word wrap. The sole player always replaces this
sentinel, so the final load in 80089428 has a valid selection. The
empty-list diagnostic at 8008FB70 itself returns immediately.

80090368 passes 80092D20 and 80092E20 to 80091D00. This places
the callbacks at output +4 and +8. 80089230 uses the latter to
set the output address in mode 6. 80089250 calls the former with
the current offset, frame slice, sample and first command following
the 0x07000000 command. Slices are bounded by 160. The command count
is the pointer difference in eight-byte units. Preserve the order
of sample advancement and the final list drain. The caller checks
the command count after construction. No runtime validation or
AI acceptance is inferred.

```sh
make census
for addr in 80088E40 8008910C 80089428 80089B20
do
    python3 tools/trial.py baserom.z64 audio_$addr
done
```
