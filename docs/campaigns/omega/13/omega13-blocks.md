# Omega XIII · The accessory block buffer

Run `python3 tools/run_trace.py pad_blocks "$ROM"` with research dependencies.
This replays the stock N64 packers and surrounding transaction loops with
simulated SI replies. No hardware or accessory is connected.

## Boundaries and shared view

The direct calls at 800934F8 and 800938F4 enter 800936D4 and 80093AA0.
The maintained [external catalogue](../../../../config/sdk_external.tsv) ends
the corresponding verified callers at exactly those addresses. The new
424 and 440 byte bodies end at 8009387C and 80093C58. They include no
following padding. The test checks all SDK catalogues for overlap.
The local functions following the two callers in the profile I objects
measure 400 and 416 bytes (`mips-linux-gnu-nm -Sn` on
`build/sdk/I_contram{read,write}.o` after the external build).
Do not extend those SDK matches over the new bodies. These are independent
reconstructions in the library-candidate group. Their names are descriptive.

802E8250 is the shared 64-byte input and output area also used for
[pulse responses](omega13-audio.md). A word view clears it from the
end, then sets the final word to one. The channel is the number of
leading zero bytes. Both forms insert a 40-byte command object followed
by FE. The address field combines the shifted block and the result from
800933F0. Command two asks for 33 reply bytes and pre-fills the 32 data
bytes with FF. Command three sends 35 bytes and expects one reply byte.
It borrows 32 data bytes only for the copy. Neither builder queues DMA.

The aligned and unaligned copy paths both transfer the byte at stack
offset 37 hex. It is **tail padding** after the checksum at 36, outside
the declared response length. The two temporary layouts in the stock
control flow are retained by GCC's fixed-size copy. Replacing the
read fill variable with a literal moves the loop limit before the fill
byte and misses two words. Across four channels, six blocks, two commands
and three padding patterns the probe compares all 64 bytes and the
adjacent guards. It checks the address call using the stock routine as
oracle, not a separate implementation of the protocol.

## Retry behavior

With SI locking, transfer, queue reception and accessory status stubbed,
the two outer loops perform one write submission and one read submission
in the success case. A reply error returns one. A bad data check with
zero status retries the read, with **four total read attempts** before
returning four. A failed read leaves the destination unchanged. These
32 cases include a successful retry and a persistent mismatch.

In eight additional cases the status command at 8008CED0 also runs.
The simulated device supplies a mismatching block reply followed by
present status for all ports. The outer loop calls the packer only once.
The nested query performs its own write/read pair, using the same
802E8250. The next outer operation is another read submission while the
command byte is still zero and the status image occupies the buffer. The
probe stops at that boundary. The next device reply and whether an
accessory would encounter this condition in play remain unknown.
