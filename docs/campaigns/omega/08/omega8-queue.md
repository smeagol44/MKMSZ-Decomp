# Track parameter and note senders

Seventeen resident IDO -O2 functions add 1,080 matching bytes.
These are **entry and protocol** findings. There is no evidence here
that gameplay calls the public-looking wrappers. All numbers below
refer to the unmodified N64 version unless marked as Trilogy.

## Recovering the entries

The N64 Trilogy archive's GAMECODE/WESSLIB.O has a sequence of
procedures in the wesstrak.c debug records. Its .text+5FF0 maps to
80082F50. The next sender differs in size. After that sender, its
.text+607C through +6550 map contiguously to 80082FE8 through
800834BC. The already matched queue receiver and track lookup are
the first two procedures in that latter span. Each recovered interval
is closed by a return with its delay slot. Each indirect driver call
returns to the same frame.

Eight 44-byte senders have the *same* instruction shape after masking
relocations. The identifying evidence comes from the callback address
loaded into a3 at the call to 800834BC, including the low half in
the delay slot. Trilogy has corresponding high/low relocation pairs,
some relative to .text, some to external function symbols. Six local
actions have distinct command constants, and their driver table byte
offset is four times that command. The four other actions were already
[verified](../02/omega2-parameters.md). This resolves the eight-way ambiguity
without inferring names from matching sizes.

| Sender | Callback handed to 800834BC | Driver command | Value in payload |
|---|---|---:|---|
| 80082F50 | 800829C0 | 7 | Zero-extended halfword |
| 80083174 | 8008311C | 18 | Zero-extended byte |
| 800831A0 | 80082A24 | 9 | Sign-extended halfword |
| 80083228 | 800831D0 | 10 | Zero-extended byte |
| 800832AC | 80083254 | 11 | Zero-extended byte |
| 800832D8 | 80082A88 | 12 | Zero-extended byte |
| 80083304 | 80082AE0 | 13 | Zero-extended byte |
| 80083388 | 80083330 | 14 | Zero-extended byte |
| 8008340C | 800833B4 | 15 | Zero-extended byte |
| 80083490 | 80083438 | 16 | Zero-extended byte |

All ten direct calls to 800834BC pass a callback. Its final parameter
now shares the receiver's TrackChange type, preserving the compiled
digest. Opcode 4 copies four words, including the callback pointer.
The existing receiver at 80083528 reads those words before dispatch
through 80083588 and 80082B38. The temporary command buffer and the
track's original command pointer have different lifetimes.

80082F7C is a separate opcode-5 path. Its two words and two bytes
are exactly what the receiver at 80082FE8 reads. At 80082F90 and
80082FD0 the stock game enters and leaves interrupt exclusion.
The analogous 96-byte Trilogy sender at .text+601C lacks those two
calls. Their presence and delay-slot scheduling account for the
108-byte stock span ending at 80082FE8. There is the same difference
at the already matched opcode-4 sender versus .text+6550. Keep the
N64 game's synchronization on both paths.

## Checks

```sh
python3 tools/trial.py "$ROM" audio_queue_notes audio_queue_changes audio_message_4 \
  audio_80082FE8 audio_80083048 audio_80083528 audio_lookup audio_80082B38
python3 tools/run_trace.py track_queue "$ROM"
```

The stock probe exercises eleven senders at four values on both
drivers (88 cases). It checks the exact payload, opcode, both cursors,
delivery through the live queue, command bytes at the driver boundary,
argument, pointer restoration and queue reset. Interrupt exclusion
and the final driver commands are stubbed. The test uses synthetic
valid handles, tracks and available queue space. It establishes no
capacity guarantee, audio output or gameplay reachability.
