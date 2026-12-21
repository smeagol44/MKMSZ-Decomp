# From a file ID to pixels

The [function ledger](../../../../config/semantics/resources.tsv) records the scope
and limits for each entry. These are assigned names for USA Rev. 0.
The [function registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md),
[resource map](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/ROM-Overlay-and-Resource-Map.md)
and [Ghidra metadata](https://github.com/smeagol44/MKMSZ-Ghidra/blob/main/analysis/functions.tsv)
identify the global table, 80065D64 loader, 8000322C dispatcher and its
type 4 and 5 codecs. The contracts below follow the matched N64 bodies
and their callers. They do not depend on the patched randomizer.

## PI queue

The SDK catalogue independently identifies initialization, manager,
thread, queue and DMA calls. Follow 80000450 → 800004AC → 80000590.
Thread 2 initializes a single-message completion queue, starts thread 3
at 800016F0, then calls 80002540. The worker marks the active transfer
complete and drains 800B7564 before 800B755C.

The producer at 80001530 and consumer at 80001794 were using different
views of one object. The 28-byte step in the producer, list operations
at offsets 0 and 4, arguments to osPiStartDma and flag accesses at +20
justify [one shared prefix and stride](../../../../src/n64/include/pi_transfer.h). The last
word stays opaque. Direction bit 0 follows the PI API. Bits 1 and 2
gate distinct cache operations. Bit 3 selects the queue and bit 4
selects insertion at its front. The inhibit word at 802E7D98 still
needs an ownership investigation. No claim of hardware timing follows
from the list tests. The only completion polled by the blocking caller
is bit 15 on its final node. Preserve that behavior even for zero bytes.

Both pop wrappers call 80002330 under an already saved interrupt mask.
Removal assumes membership when nonempty. 80002488 builds a list at a
caller-selected stride, so a Link need not be embedded in a PI transfer.

## File and workspace ownership

80065CE0 and 80065D64 index the same 12-byte table at 800A4410.
Only flag 1 takes the compressed branch. The size query reads a fixed
0x400 bytes into shared workspace and returns the big-endian first word.
The loader seeds a 4,096-entry dictionary in that workspace. Literal
bytes follow the entries. Later phrases point into decoded output, so the
previous phrase and the next first byte form one contiguous range.
8007C620 uses a 0x5000-byte arena buffer for compressed input. 8007C938
increments the free index before checking the early width transition.
8007C620 returns a count of input words. The wrapper ignores it. The
shared declaration corrects the old void import without changing the call.

The arena at 80066360–800664BC uses numeric 32-bit addresses. Bump reserves
a link, rounds the payload to eight bytes and stores the previous cursor
in the following link. Rewind subtracts eight from the supplied payload.
The decoder gives back its buffer this way. No independent free or bounds
check occurs. Short byte operations at 8007CBD0 and 8008E830–8008E87C
are direct loop contracts. The unaligned path at 800202CC and the phrase
emitter both call the forward copier.

## Embedded images

The package code width rules do not apply to embedded images. In
8000322C tag 2 uses a 24-bit little-endian length, tag 4 has separate
flag and token streams, and the exact 05000000 word forces tag 5.
The type 5 dispatcher rounds cursor growth to four-pixel groups and
pairs of rows. The matched decoder at 80065E00 selects a model by six
bits, dispatches four-bit codes 13–15 to transparent runs and uses the
other codes as pattern classes. It always writes two rows per block.
Keep the product expressions on their source lines and the constrained
registers in the [inventory](../../../register-constraints.md). Preserve incoming
s1 on unsupported tags.

## Private reproduction

Run with the research dependencies and a verified image.

```sh
python3 tools/run_trace.py pi_transfer "$ROM"
python3 tools/run_trace.py image_dispatch "$ROM"
python3 tools/packages.py "$ROM"
```

The first probe executes stock instructions with synthetic requests,
stubbed submission and mask calls, and completion supplied only for the
last node. It checks seven split cases, four queue orders including empty
pops, 256 literal entries and eight width boundaries. The second checks
514 header and saved-register cases with the type 5 callee stubbed.
The independent host codec reproduced the consumed streams in all 58
flag-1 entries, 6,137,036 decoded bytes in total. Only 26 had entirely
zero tails. This checks stream grammar, not trailing data ownership.
