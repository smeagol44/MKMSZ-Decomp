# Omega XIII · Resident I/O and audio

## Pulse commands, scheduler and SI

Four USA Rev 0 library candidates, independently reconstructed from
resident instructions, add 2,308 matching bytes. Each has direct callers,
one contiguous extent, no shared bytes and no open exits in the
pre-promotion census. No external code supplied the bodies. The
[resident check](../tools/trace_resident_io.py) rejects overlap with any
SDK catalogue. These independent library matches do not establish original
game symbols. In particular [Omega IX](omega9-actors.md) found no full
profile I match for io/motor. Hardware identity remains provisional.

| Entry | Bytes | Calling instructions |
| --- | ---: | --- |
| 8008B430 pad_probe_once | 464 | 80001908 |
| 8008CFD0 pad_stop_pulse | 400 | 80001F50, 8000214C, 800021F8 |
| 8008D160 pad_start_pulse | 400 | 800020D4 |
| 8008D2F0 pad_prepare_pulses | 1,044 | 80001CD0, 80001F48, 800021F0 |

Boot sets the latch before reading time. Below half the unsigned 64-bit
clock value it creates a private one-slot queue, recomputes the threshold
and waits on a one-shot timer. Timer storage spans stack offsets 0x20–0x3F,
followed by the queue and its message. The pinned GCC swap build
needs empty register constraints to preserve the interval, timer base
and 64-bit subtraction order. The direct expression instead subtracts
into a2/a3, losing two instructions. The boot call queries four channels
using [the previous packet helpers](omega12-pad.md), always waits after
both transfers, initializes two further queues and returns the **read**
submission status. Even an unsuccessful submission leaves the latch set.
The next call returns zero without probing. The game ignores the result
and selects one channel.

The [temporary stack probe](omega11-process.md) forwards the setup
result through 80001CBC. The new [device view](../src/pad_motor.h)
covers observed fields only. Setup stores queue, channel, zero at +0
and 0x80 at +0x65 **before** testing RAM block 0x400. It retries write
status 2 once. Other failures propagate, except read status 2 becomes 4.
A successful read with a final byte different from 0x80 returns 11.
Only success replaces the two command buffers. All observed game calls
choose channel zero. No guard protects an invalid channel.

Each 64-byte buffer starts with one zero per preceding channel. A
40-byte copy contains FF, the lengths 35 and 1, command 3, address
0xC01B, 32 equal bytes and an FF placeholder. The last copied byte
is structure padding. It precedes FE and is outside both lengths.
The stock address CRC routine at 800933F0 gives 1B for block 0x600.
The data CRC at 80093438 independently gives EB for 32 bytes of value
one and zero for 32 zero bytes. This explains both previously observed
response constants. Copying via the compiler builtin allows unaligned
channel offsets. No assumption about the value of padding is needed.

Each request acquires SI access, sets the command to 3, sends one
buffer, waits, reads into 802E8250, waits again and releases access.
The next ordinary controller read must repack because its cached
command is no longer 1. The pulse request returns the port error first
(bits 7–6 shifted right four), then 4 for CRC disagreement or zero.
Neither the transfer nor the wait result selects that status.

The [worker](../src/segment_wp_8000209c.c) sets active even on an
unsuccessful start and still waits through the off phase if the first
wait exhausts the duration. Both the final worker stop and
[cancellation](../src/controller_io.c) reissue setup and submit stop
even if setup fails. Old command storage therefore matters across a
failed reprobe. This does not prove an accessory actually responds or
a failed transfer ever generates a completion event.

## Reproduction

Run from the repository root with the verified private ROM.

```sh
python3 tools/trial.py "$ROM" io_8008B430 io_8008CFD0 io_8008D160 io_8008D2F0 controller_io segment_wp_8000209c pad_accessory queue_setup
python3 tools/trace_pad_motor.py "$ROM"
python3 tools/trace_pad_pif.py "$ROM"
python3 tools/trace_resident_io.py "$ROM"
python3 tools/trace_actor_contracts.py "$ROM"
```

The [stock probe](../tools/trace_pad_motor.py) exercises six clock cases
including a low-word borrow, nine setup outcomes and channel combinations,
64 response cases and both teardown paths. It executes the stock clock
reader, divider, CRC helpers, packet code and worker. CP0, timer
submission, RAM transfers, SI operations and waits are synchronous
substitutes. Ports 1–3 and service failures are synthetic. No runtime
claim follows about arena capacity or the physical accessory.
