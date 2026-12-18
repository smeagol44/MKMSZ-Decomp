# Omega II · Audio setup, DMA and frame delivery

Static USA Rev. 0 analysis builds on
[Sounds and Music](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Sounds-and-Music.md).
Every row uses IDO -O2 and covers a single closed, unshared global census
range through the return delay slot. Ends exclude any following alignment.
Use `python3 tools/trial.py "$ROM" audio_8007D4A8` with the relevant start
in the unit name, then the full native build for the joint IDO hook unit.

| Entry | End | Incoming VA | Bytes | Behavior |
|---|---|---|---:|---|
| 8007CC04 | 8007CCA0 | 80083E24 | 156 | Invalidate, request DMA and block for its completion |
| 8007CCEC | 8007CEE0 | 800013F4 | 500 | Initialize the queue and synth, convert parameters for mode 6 only |
| 8007D3FC | 8007D4A8 | 80000EF4 | 172 | Rotate three frames and toggle between two command buffers |
| 8007D4A8 | 8007D658 | 8007D434 | 432 | Submit previous PCM, size this frame and populate the RSP task |
| 8007D658 | 8007D82C | 8009086C via 8007D82C | 468 | Find or fill a cached sample block |
| 8007D82C | 8007D860 | 800901EC via 8007CCEC | 52 | Initialize the block lists once and return the DMA callback |
| 8007D860 | 8007D9B0 | 8007D4B4 | 336 | Poll DMA messages and recycle old blocks |
| 8007D9E0 | 8007DA34 | 8007CEAC | 84 | Register the existing WESS player callback |
| 8007DA60 | 8007DC28 | 80001388 | 456 | Apply selected words from the fifteen-word configuration |

## The two indirect entries

The cold boot path through 8007CCEC writes 8007D82C at sp+6C, offset
0x10 of the config passed to 8007CEE0. This argument reaches 80088D00
as a1 and then 80088E40 on first initialization. The load at 80088EA0
and store at 80088EAC copy it to +0x24 of the synthesizer. 80088FF0
passes it to 80090174 which calls it at 800901EC. The supplied context
address is unused by the factory. 8007D854 constructs the return VA
8007D658, classified as after-return in the initial census. The store
at 800901F4 puts it at +0x30. Loads from this slot feed calls at
8009086C, 80090958 and 80090A98. The callback spills its third argument
without consuming it. Its hit test compares the start unsigned and the
end signed. On a miss, odd addresses request an even DMA start and add
the low bit back to the physical address. Exhaustion reports an error
and converts the active list head itself, with no block dereference.

## Preserved details

The frame producer keeps the ignored AI submission result and the
original reserve, mask, rounding and minimum tests. The boot end and
audio microcode start have distinct linker labels at 80098340. The
ucode size word at task +0x14 is untouched. Padding locals reproduce
IDO stack offsets without reads. The three diagnostic sites at
8007D58C, 8007D6F4 and 8007D8C8 pass string addresses 800B3D04,
800B3D10 and 800B3D1C and two zero words. The indirect call at 80083B90
preserves a0 through a2. The registered 800012CC forwards a0 to the
empty 80017F68. These local ABI views and the shared boot configuration
still reproduce the existing units. No runtime diagnostics or fixes
are inferred.
