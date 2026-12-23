# The library at 80088CC0 to 80098270

The last large unresolved area was Nintendo's own library. Its version is
**libultra 2.0I**, built with GCC. That settles what each piece is and which
rule applies to it.

| Part | Functions | Bytes | Result |
| --- | ---: | ---: | --- |
| C routines that no identified SDK object covered | 30 | 10,772 | Exact C, written from the target |
| Routines written in assembly by Nintendo | 25 | 4,452 | Identified. Rebuilt from the external sources and compared |
| Other hand-written assembly | 10 | 1,024 | Commented source in [asm](../../../../asm/) |

## C routines

All 30 need the assembler that fills delay slots, which is why earlier trials
under the game's own profile stayed a few words off. Each is its own unit.

| Group | Functions |
| --- | --- |
| [64-bit arithmetic](../../../../src/n64/resident/math/) | Ten one-line operators for the IDO code, which cannot divide 64-bit values itself, and two division records |
| [Text formatting](../../../../src/n64/resident/runtime/) | `string_format` with everything below it: format parser, conversions, integers, doubles |
| [Parallel interface](../../../../src/n64/resident/platform/) | The device manager thread, its access queue and the cartridge record |
| Disk drive | Device record, interrupt handler and transfer stop. The library links them in, nothing shows that the game uses a drive |
| Memory pak | `pak_release_chain`, called when a file is deleted |

Nothing was copied from published source. The structures and names come from the
code, its strings and its callers.

`pi_acquire_access` and `si_acquire_access` repeat the body of their queue setup.
Writing that as an inline helper explains why each call loads the queue
address again, and **removed the register binding** that the second one had.

### Behavior worth knowing

The [probe](../../../../tools/traces/platform/trace_c_library.py) compares the
stock code with Python on 508 texts and 1,670 integer cases. Three results
differ from ordinary arithmetic, and all three are in the original:

* **64-bit division.** With a divisor above 32 bits, a dividend of exactly two,
  four, eight and so on times the divisor gives a quotient one too low and the
  divisor as remainder. The hand-written routine stops aligning one step early.
* **`long_divide` and `wide_divide`** adjust a result as if the processor rounded
  down. A positive value and a negative divisor give a quotient one too high
  when a remainder is left. The formatter only passes positive divisors.
* **`%.2f` of 0.006 prints 0.00.** When the first digit falls just behind the
  last printed place, nothing is rounded up.

A native build that uses the host's own operators or `snprintf` differs in
these cases. No use in play is known where it matters.

The disk routines were read and matched, never run.

## Assembly by Nintendo

[sdk_asm.py](https://github.com/smeagol44/MKMSZ-Decomp/blob/be68e8c/tools/sdk_asm.py) assembles the external sources with the
pinned assembler and compares every bit that no relocation covers. The
relocated symbols must then agree across all routines. The sources
stay outside this repository, and the routines count as SDK, not as C.

**One difference in revision.** The target's exception handler clears the RSP
interrupt but not signal 3, unlike the published 2.0I source. The catalog
marks the seven routines of that object with their own profile.

## Assembly kept in this repository

[context.s](../../../../asm/context.s) gained the stack pointer helper.
[interrupt_guard.s](../../../../asm/interrupt_guard.s) has the sequencer's own
interrupt switch and [wide_divide.s](../../../../asm/wide_divide.s) the 64-bit
division for the compiler. All of them use registers in ways C cannot
express, such as a return address kept in t5. They are not in the external
library, and `tools/contexts.py` checks their bytes.
