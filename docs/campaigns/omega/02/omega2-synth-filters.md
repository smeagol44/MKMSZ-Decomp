# Omega II · Synthesizer filter setup and command lists

These routines are independently reconstructed from resident USA
Rev 0 text. As with the [frame builder](omega2-synth-frame.md), their
interfaces suggest audio library provenance. No source from an SDK or
particular release is assumed. The N64 stock boot configuration
determines the graph. All 13 intervals from the 98372be census have
zero shared bytes. They include the return delay slot and exclude
subsequent alignment.

| Entry | End exclusive | Bytes | Incoming VA or callback source | Operation |
|---|---|---:|---|---|
| 800900BC | 80090174 | 184 | 8008903C | Initialize voice filter and work area |
| 80090174 | 80090224 | 176 | 80088FFC | Set sample callbacks and DMA |
| 80090224 | 800902B0 | 140 | 8008901C | Initialize rate to 1.0 |
| 800902B0 | 8009030C | 92 | 80088F18 | Initialize type 6 bus |
| 8009030C | 80090368 | 92 | 80088F60 | Initialize type 7 bus |
| 80090368 | 800903AC | 68 | 80088EC0 | Install output callbacks |
| 80090EC0 | 80090F9C | 220 | 800902E0 via 80091D00 | Clear two buffers and visit voice inputs |
| 80090F9C | 80090FCC | 48 | 8008905C | Append type 6 bus input |
| 8009151C | 800915F0 | 212 | 8008904C | Bind, append, reset or forward a parameter |
| 80091D20 | 80091E60 | 320 | 8009033C via 80091D00 | Clear and mix each input |
| 80091E60 | 80091E90 | 48 | 80088F94 | Append type 7 bus input |
| 80092D20 | 80092E20 | 256 | 80090388 via 80091D00 | Interleave and write output |
| 80092E20 | 80092E48 | 40 | 80089084 | Set input or output address |

## Callback evidence

The first argument to 80091D00 points to the common 0x14-byte
header. Its second and third arguments populate +4 and +8. Retain
both zero halfword stores, the +10 type and the separate zeroing of
the input. The stock cold-boot route through 80088E40 establishes the
following chain before the first frame.

* 800901EC calls 8007D82C with the address of the DMA context slot.
  The factory returns 8007D658 without consuming the context. The
  empty test in the factory avoids an IDO spill while retaining the
  incoming argument. See [the DMA evidence](omega2-audio-boot.md).
* 80089250 calls 80092D20. Mode 1 at 80089084 has already connected
  the type 7 bus, so the diagnostic at 80092D6C does not protect a
  possible null input. 80092D88 calls 80091D20 through that bus.
* 80088F94 attaches exactly one input on stock boot. 80091DE0 then
  calls 80090EC0. The optional route through 80089B20 would instead
  use the +20 subobject with 80092140 at +4. 8008905C attaches one
  voice per construction iteration. Both buses have capacity 32.
* 80090F58 loads +4 of those voice filters, installed as 80090FD0 by
  800900E4. The separate census label 80091004 is beyond its
  prologue. Neither range is claimed here.
* 800915D8 forwards to the input at +0. Mode 1 at 8008904C sets it
  to the rate filter, whose +8 is 8009207C via 8009024C. Forwarding
  includes an explicit null check.

The +26/+24 initialization pair at 800900BC occurs twice. In
8009151C the queue owner in v1 is live through the mode 3 tail store.
Modes 4 and 9 reuse v1 for the checked input on disjoint paths.
80092D20 has an empty tied constraint for the returned cursor before
the four appends. No value is synthesized. Use the ordinary GCC
profile for the two bus input appenders and the [assembler
profile](omega2-synth.md) for the other units.

```sh
make census
for addr in 800900BC 80090174 80090224 800902B0 8009030C 80090368 80090EC0 80090F9C 8009151C 80091D20 80091E60 80092D20 80092E20
do
    python3 tools/trial.py baserom.z64 audio_$addr
done
```
