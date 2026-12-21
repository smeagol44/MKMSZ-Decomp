# Omega II · Synthesizer lists, timing and arena

The stock USA Rev 0 census at 98372be gives one closed interval per
entry below, through the return delay slot with zero shared bytes.
These are independent reconstructions from resident text. The
MKMSZ-Randomizer Wiki *Sounds and Music* describes the boot allocation
order and the single initialization. The *Function Registry* documents
8008910C as the sample clock owner. This pass adds static evidence.

| Start | End exclusive | Bytes | Direct call example | Operation |
|---|---|---:|---|---|
| 80088D00 | 80088D2C | 44 | 8007D3C8 | Set 800A8210 and initialize once |
| 80088D2C | 80088D5C | 48 | 8007D9C4 | Clear the incoming first word via 800894D0 and reset 800A8210 |
| 80088D5C | 80088D7C | 32 | 8007D158, 80088FE4 | Insert after a node |
| 80088DF0 | 80088E38 | 72 | 80001420 | Round the request to 16 bytes and advance only if it fits |
| 80089300 | 80089354 | 84 | 80089280 | Drain the +14 list into +4 |
| 80089354 | 80089394 | 64 | 800895AC | Unlink one node and queue it at +14 |
| 80089394 | 800893DC | 72 | 800891B0 | Convert callback microseconds to samples |
| 800893DC | 80089428 | 76 | 800898D0 | Convert and clear four low bits |
| 800894E0 | 80089530 | 80 | 8007DA1C | Copy the current sample and prepend the player under a saved mask |

The heap descriptor at 802ECCB0 is initialized by 80088DB0.
The first two word arguments of 80088DF0 remain unused. It truncates
the product to a word, compares addresses unsigned, accepts equality
and returns zero on exhaustion. The timing conversions multiply in
single precision, divide and add in double, then round back to single
before truncating. The four consecutive doubles at 800B3D70 are
1000000, 0.5, 1000000 and 0.5. Keep both pairs at their own addresses.

The two-word list prefix occurs on DMA blocks and the 0xDC-stride
objects initialized in 80088E40. The same initializer sets up the
0x1C-stride update list at +2C. The independent 0x1C-stride voice
array is indexed by [the driver](omega2-voice.md). The +8 and +16
fields come from the selection loop at 80089754. The other
declarations of 8008EB50 in the deque and startup units now declare
the word return used by 800894E0. The resident mask routine forms
v0 from the previous masks and returns it unchanged.
Only 800894E0 consumes it here.

## Reproducing the assembler choice

The existing period GCC and paired GNU assembler handle these
routines. For the isolated GCC units named by
[config/gcc_swap_units.tsv](../../../../config/gcc_swap_units.tsv) the assembler
runs with `-G 0 -mips3` and may fill branch delay slots. The ordinary
profile keeps its assembler `-g`, which disables swapping. The C
compiler flags and emitted instructions passed to the assembler are
unchanged. In 80089300 this places the stack release in the return
delay slot. In 80088D00 the store to 800A8210 occupies the call delay
slot. The ordinary profile already matches 80088D5C.

Use one unit per line under the `unit` header. The validation rejects
missing units, duplicate entries, conflicting compiler profiles,
multiple functions, IDO, data and switch vectors. Each named routine
still passes the ordinary linked length and complete byte comparisons.
The regression fixture assembles identical compiler output both ways.
No instruction rewriting or SDK input is involved.

```sh
PYTHONPATH=tools python3 -m unittest discover -s tests -p test_swap_profile.py
make census
for unit in $(tail -n +2 config/gcc_swap_units.tsv) audio_80088D5C memory deque
do
    python3 tools/trial.py baserom.z64 "$unit"
done
```
