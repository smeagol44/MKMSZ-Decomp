# Omega XII · Controller packets and VI context exchange

Five independent reconstructions from USA Rev 0. Names describe observed
behavior. No external library source or binary was used. These remain
library candidates. Each had a direct call root, one contiguous extent,
no shared bytes and no open exits in the pre-promotion census. The
[resident I/O check](../../../../tools/traces/platform/trace_resident_io.py) rejects any overlap with
SDK catalogues. In particular the verified pad data reader at 8008B2D0
between two new entries keeps its separate ownership.

| Entry | Bytes | Call sites |
| --- | ---: | --- |
| 8008A850 vi_current_framebuffer | 56 | 80000E50 |
| 8008B220 pad_begin_read | 176 | 800019D8, 80001D80 |
| 8008B36C pad_pack_read | 184 | 8008B248 |
| 8008B600 pad_unpack_status | 180 | 8008B20C, 8008B5A8 |
| 8008B6B4 pad_pack_status | 188 | 8008B1A4, 8008B554 |

## From the frame loop to SI

[Omega IX](../09/omega9-actors.md) left 800019C8 partial pending evidence
about its callee. The [frame loop](../../../../src/n64/resident/runtime/frame_loop.c) calls it after
controller dispatch and before optional contact updates. The wrapper
passes queue 802E72A8 to [pad_begin_read](../../../../src/n64/resident/libultra/io/osContStartReadData.c) and
ignores its return, as does the poll path after consuming a sample.
The 40-byte wrapper is now called pad_request_sample and retains its
existing digest.

The read starter serializes access to SI. Unless the previous command
at 802C0FE8 is already 1, it packs a poll, submits a direction-one
[transfer](../../../../src/n64/resident/libultra/io/__osSiRawStartDma.c) and waits for a queue message even
if submission returned an error. It then fills the buffer backwards with
sixteen **words** of value 255, zeros word fifteen and requests a
direction-zero transfer. It sets the command to 1 even on failure,
releases access and returns that read result. There is no wait for
the read inside this routine.

[PadPif](../../../../src/n64/include/pad_pif.h) overlays the sixteen words at 800C1200 with
eight-byte records. A poll starts with FF 01 04 01 and a status query
with FF 01 03 then its command (zero at both observed calls). Each
reserves four FF bytes. The packers append FE after the last port and
set word fifteen to 1. On poll success 8008B328–8008B33C copies a button
halfword at +4 and two stick bytes at +6 and +7. The status parser takes
bits 7–6 of byte two and shifts them right **four**, producing errors
0, 4, 8 or 12. Only success replaces the previous type (low byte first
at +4, high at +5) and status (+6) and includes that port in the mask.

The channel count at 80111EB6 bounds both packet indexing and mask
shifts. Boot writes four at 8008B550. The setter at 8008B770 clamps
the byte to four at most and resets the command to FE. The game
requests one port at 80001910 just after initialization. The probe
checks all byte inputs, the boot store, CPU and assembly region
stores with displacements 1EB0–1EB7 and recognized materializations
of the count address. This relies on intact driver storage. These
scans cannot exclude arbitrary pointer aliases.

## Current and pending video state

The submission at 8008ADF8–8008AE00 stores its address at +4 through
800A9324. The VI update loads that pending context at 8008AE3C, reads
the current pointer from 800A9320 at 8008B0AC and exchanges the two
at 8008B0BC and 8008B0CC. It copies 48 bytes from the new current
context back into the next one, which can obscure the distinction
in snapshots. The [getter](../../../../src/n64/resident/libultra/io/osViGetCurrentFramebuffer.c) reads +4 through
800A9320 while interrupts are disabled and restores the prior enable
bit. The frame tick compares the returned address against two slots.
The earlier vi_get_context at 80093130 returns the pointer itself.

## Verification and limit

Run the following with a private clean image. The packet probe covers
ten requests, 341 combinations of channel count and response errors,
six read sequences and a VI submission followed by the stock exchange
and copy with the pending register supplied. It stubs SI arbitration,
transfer and receive calls, models the interrupt leaves and maps VI
registers as memory. No hardware timing or real error recovery is implied.

```sh
python3 tools/run_trace.py pad_pif "$ROM"
python3 tools/run_trace.py resident_io "$ROM"
python3 tools/run_trace.py actor_contracts "$ROM"
python3 tools/run_trace.py display_contracts "$ROM"
python3 tools/run_trace.py frame_loop "$ROM"
python3 tools/trial.py "$ROM" io_8008A850 io_8008B220 io_8008B36C io_8008B600 io_8008B6B4 segment_wp_80000e24 controller_io segment_wp_800019f0 frame_loop
```

The 464-byte one-time initializer at 8008B430 stays in assembly. A local
GCC trial with a four-doubleword timer, a queue and a token produced
456 bytes. Its time subtraction went straight into the argument pair.
Stock computes into v0/v1 then copies to a2/a3 at 8008B51C–8008B520.
Constraining registers still left the copies in the wrong order.
