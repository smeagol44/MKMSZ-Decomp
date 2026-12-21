# Omega II · Synthesizer voice updates

The stock US census at 98372be marks all eight resident entries by
direct calls. Each extent includes its return delay slot and has no
shared bytes. The gaps before 800895D0, 80089830, 80089930, 80089A80
and 80089B20 stay outside the matches. These are static findings.

| Entry | End exclusive | Bytes | Direct call example | Operation |
|---|---|---:|---|---|
| 80089530 | 800895CC | 156 | 8008771C | Release now or queue type 0 |
| 800896F8 | 800897B0 | 184 | 80089618 | Select from the lists or nominate a replacement |
| 800897B0 | 8008982C | 124 | 800876F4 | Queue type 15 |
| 80089830 | 80089924 | 244 | 80086670 | Queue type 13 with eight incoming arguments |
| 80089930 | 800899C0 | 144 | 80086F30 | Queue floating-point type 7 |
| 800899C0 | 80089A78 | 184 | 80087854 | Queue type 11 with signed target and duration |
| 80089A80 | 80089B10 | 144 | 80087318, 800875A4 | Queue type 12 from an unsigned byte |
| 80089B10 | 80089B18 | 8 | 80087810 | Set the priority halfword |

Refer to [the caller evidence](omega2-voice.md) and
[the list and timing helpers](omega2-synth.md). 800896F8 tests
pending before available, then walks active only if both are empty.
The active scan compares signed priorities and includes ties. It skips
units with nonzero +D8. A zero return can still mean an ordinary
selection through the out pointer. The caller 800895D0 initializes
that pointer before the call and establishes the two-way link at
800896CC. Its unguarded first update allocation during replacement
remains outside this batch.

The six dispatch sites share one callback target. In 80088E40 the
setup loop passes the unit's +8C subobject to 800900BC and stores that
address at +C. 800900BC supplies 8009151C to 80091D00, which writes
it into the callback slot at +8. The mode-3 branch at 80091568 queues
the record by its leading link. The dispatchers check both the voice
binding and the result of 800892BC before submitting. On allocation
failure 80089530 leaves a delayed binding intact. The allocator
already clears the link, so this dispatcher omits the second clear.

80089830 reads the stacked arguments at caller SP+12, +17, +1B and
+1C, preserving the 16-, 8-, 8- and 32-bit views on big-endian O32.
The +1A field comes from the voice, while the rate enters through
a3. Both timed setters use 800893DC. The delayed sample addition is
unsigned. The final priority setter matches with the ordinary GCC
profile. The other seven use the assembler profile described above.

```sh
make census
for addr in 80089530 800896F8 800897B0 80089830 80089930 800899C0 80089A80 80089B10
do
    python3 tools/trial.py baserom.z64 audio_$addr
done
```
