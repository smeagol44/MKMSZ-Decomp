# Omega X · Resident audio, projection math and device transfers

Independent C reconstructed from USA Rev 0 resident text. Names describe
behavior. These are library candidates under the same convention as
[the existing synth units](../02/omega2-synth.md). No vendor code, supplied
object or historical C is linked. The canonical Wiki *Function Registry*
identifies the sample-clock owner at 8008910C. *Sounds and Music*
documents the stock sample path and separate donor-sample tests. The
observations here are static evidence from the original game only.

## Source and rate stages

Follow the [existing graph](../02/omega2-synth-filters.md) into the individual
voice. 80090224 installs 80091E90 at +4 and 8009207C at +8. The graph
builder binds the sample input at 8008902C and the voice to the rate
stage at 8008904C. The voice pull helper calls the rate input at
8009167C. The rate pull invokes the sample input at 80091EE0 or 80091FD4.
Both paths pass a local offset initialized to 0x140. The source may
change it. A zero frame count appends nothing.

* Mode 8 selects copy instead of resampling. Mode 7 passes one word of
  float bits in the argument slot (800911D8). Reset 4 clears the
  fractional carry and bypass and restores initial flags. Modes 4 and
  9 pass **zero** to the next stage. Unknown modes retain the argument.
  The meaning of the separate +30 flag remains open. The nine cases at
  800B4078 are linked and verified by the ordinary GCC switch path.
* Preserve the double comparison at 800B4070 against 1.99996, single
  precision replacement, quantization in 1/32768 steps and fractional
  carry before the input call. The command uses the rate reloaded
  afterwards. The empty tied cursor follows the same constraint as the
  output stage at 80092D20. It emits no instructions.
* The sample parameter callback selects 800903B0 for kind zero and
  calls 80092E50 at 80090C84 to copy 32 bytes from loop +0xC into the
  second 32-byte allocation in 80090174. The byte loop copies forward
  in increasing order and returns no consumed value. 800904B8,
  800905D8 and 800906F0 call 80090D3C with three extra stack arguments.
  The middle call adds flag 2 and references that loop state. The first
  allocation supplies the decoder state. Only a positive byte count calls
  the DMA callback installed via 8007D82C. Round the address down by
  the low three bits and extend the transfer to the **next** multiple
  of eight, including a whole eight extra bytes for an aligned end.
  The decode itself is a command for the audio task.

The contracts assume the stock graph, valid wave data, ordinary finite
rates, frame-sized requests and sufficient work and command memory.
No buffer checks or policies for malformed banks are implied.

## Voice ramps

800900E4 installs the voice pull. Its continuation calls 800915F0 at
800911FC, 800913F4, 80091454 and 800914C8. This is evidence for the
callee even though the caller spans two census entries. 8008904C binds
the input before registration at 8008905C. The diagnostic on a null
input at 80091660 does not recover from an invalid graph.

* Mode 9 enables the mixer at +48. Mode 4 disables and arms a reset.
  An active nonempty request advances the source by two bytes per
  sample. The four destination offsets use the same displacement from
  0x440, 0x580, 0x6C0 and 0x800. A reset emits five additional packets
  and selects 0x0309 in place of 0x0308.
* 80091108 clears elapsed time and copies the attack length from the
  [start update](../02/omega2-synth-updates.md) into +34. 80091128 copies
  pan to +18. Complementary indices select gains from the 128
  halfwords at 800A91A0 (32767 through 0). As with the original graph,
  indices are assumed in range. The table declaration must allow aliasing
  for the old compiler to schedule the stores correctly.
* Once elapsed reaches the length, 80091218–80091280 installs target
  levels directly. Otherwise 80091298 and 800912C4 pass each current
  level, elapsed samples, signed whole and unsigned fractional part of
  the corresponding ramp to 80091C74. Its two callers and the paired
  0x09 command words agree on the split. The bounded exponentiation
  uses single precision, drops subgroups of fewer than eight samples
  and preserves the signed shift. A/B records the order of the two
  paths without assigning a speaker or a meaning to control byte 15.

## Wave selection and pulls

The graph passes mode 1 directly to 80090B90 at 8008900C. This mode
does nothing. 800901A8 installs the same parameter handler and the
default ADPCM pull. A start at 800910E8 passes the update's wave via
mode 5 through the voice and rate handlers. The sample parameter
callback conforms to the existing integer-returning type but has no
defined result. The direct setup discards it and the only forwarding
call at 80092124 overwrites v0 with zero. Keep those calls in effect-only
contexts. Mode 4 rewinds the current wave and restores its repeat count.

The [bank initializer](../02/omega2-voice.md) resolves wave +0xC and +0x10.
On kind zero the callback installs 800903B0, truncates the shared
length to a multiple of nine bytes and reads the two predictor header
words. The pull emits a book load from eight bytes past this header.
Each nine-byte block provides sixteen samples. Keep the distinction
between a zero block offset on initial entry, which skips 32 bytes,
and the wrapped path, which restores loop history and starts from
the block following the loop point. Missing data yields an explicit
clear. Even an entirely silent tail advances the encoded address.

Kind one installs 800907F4 at 80090CA0. It uses two bytes per sample,
no book and no decoder. On wrapping, both the DMA source and the
destination can need alignment. The additional copy runs if either
displacement is nonzero. Keep the address update in each arm of the
tail branch. It is independent of the sample position update.

Both pulls enter loop handling only on a strict overrun with repeats
remaining. The inner loop tests the residual span, with no added
termination at a finite counter reaching zero. Positive loop length
is a caller requirement. The stock bank has 598 kind-zero waves and
60 loop references, all infinite and with spans from 1,512 to 44,156
samples. Kind one is statically selectable but absent from this bank.
The following extends the checks in the bank report, with `rom` read
by `layout.read_rom`.

```python
spans = []
for i in range(598):
    p = 0x94C138 + 24 * i
    assert rom[p + 8] == 0
    assert struct.unpack_from(">ii", rom, 0x950490 + 264 * i) == (2, 8)
    length, = struct.unpack_from(">I", rom, p + 4)
    loop, = struct.unpack_from(">i", rom, p + 16)
    if loop != -1:
        assert 0 <= loop < 60
        start, end, count = struct.unpack_from(">III", rom, 0x94F950 + 48 * loop)
        assert start < end <= length // 9 * 16 and count == 0xFFFFFFFF
        spans.append(end - start)
assert (len(spans), min(spans), max(spans)) == (60, 1512, 44156)
```

## Delay-slot swapping and switch verification

The [original isolated GCC profile](../02/omega2-synth.md) rejected all
switches. The extension allows exactly one bounded, scoped switch in
a single non-debug GCC function using the paired assembler's default
delay-slot scheduling. The object must have one entry, read-only
vector data, only local text relocations for its slots, and no other
live data. Carry the placement through to link. The normal production
and trial paths require matching site, address, order, digest, base
relocations and ROM data at the same time as exact text. No vector
bytes count as text. The synthetic swap test checks repeated targets,
changed order, missing relocations, unrelated data and placement errors.

The regenerated catalog includes the four bounded dispatches at
8008FCA8, 800910B0, 800920A4 and 8009254C. They index 6 configuration
cases, 17 voice update values, 9 rate modes and 8 delay settings.
A catalog entry provides placement even before its owner is matched.
Other upper resident dispatches remain excluded. The library candidate
group now includes the adjacent delay coefficient and byte copy helpers.

```sh
make census
python3 tools/switch_data.py baserom.z64 | cmp - config/switches.tsv
python3 tools/switch_scan.py baserom.z64
PYTHONPATH=tools:tests python3 -m unittest test_swap_profile test_debug_profile test_switch_data
```

## Voice callback ownership and command 15

The [old split](../02/omega2-synth-filters.md) separates the frame setup
80090FD0–80091004 from the first head load at 80091004. The latter
uses s0 set from a0 at 80090FE0. Its common epilogue restores the
same ten registers and releases the same 0x50 bytes. The only two
aligned raw words equal to 80091004 in the ROM are at B1DC0 and
B1DE0 in resident data, each preceded by its own resident address.
No direct transfer targets that load. No interpretation of these
data records is needed to assign the 1,356-byte callback.

800900E4 installs the prologue as the voice pull. 80090F58 invokes it
through the auxiliary bus. The [stock probe](../../../../tools/traces/audio/trace_synth_pull.py)
observes both PCs in order and checks s0 and the frame depth at the
second. The linked function has one return and its own 17-slot switch.
With the exact function entered into the manifest, the unchanged
census assigns the whole interval to 80090FD0 with zero shared bytes.

The callback retains future updates when their sample distance exceeds
the remaining frames. Equality is due. Start 13 installs the wave,
activates the voice and sets rate bits through the input. The paired
mix gains +20/+22 use start byte +13 and its complement. In contrast,
a **live** stream command 15 at 800874B8 calls 80089A80, just like
pan. Its queue item is type 12. The shared handler at 800911E8 mixes
the previous span, advances levels, then writes the new pan at 8009130C.
Type 16 would change +20/+22. No type-16 producer or separate audible
effect is inferred. This resolves the previous two partial reviews.
Type 11 is produced from a signed short and uses its squared level.
The caller supplies ordered times and indices in the gain table's
range. Diagnostic calls on unusual gaps do not clamp them.

Run `python3 tools/run_trace.py synth_pull baserom.z64` and
`python3 tools/run_trace.py wess_start baserom.z64`. The former installs a
single-voice graph with a private arena, binds a synthetic voice and
stubs only sample DMA. It exercises start, command 15, delayed and
boundary consumption, stop and reset, ADPCM loop, silent tail,
synthetic PCM, fractional rate and bypass. It checks command generation
and queue state without running the RSP or testing audible output.

## Optional delay graph

The [prior five ring and filter helpers](../02/omega2-synth-delay.md)
now have a typed owner. The delay occupies the last 0x2C bytes of
the 0x4C auxiliary object. The attachment at 80089B20 supplies the
auxiliary object as input via 800924F0, then registers the embedded
filter as the main input. The initializer at 8008FC24 installs
80092140 at +4 and the separate setter 80092504 at +28.

The preset vector at 800B3F38 dispatches modes 1–5 to records at
800A9010, 800A9078, 800A9128, 800A9150 and 800A9100 respectively.
Mode 6 reads the pointer at configuration +20. After the section
count and ring length come eight words per section. The first
two set the start and end delays. The next three control mixing.
A nonzero sixth enables rate variation, with depth relative to the
span from the seventh. A nonzero eighth enables a separate coefficient
table and eight bytes of state. The preset lengths fit the unsigned
16-bit clearing index and rate-enabled spans are positive.

The last section of presets 1 and 2 has a coefficient of 20480.
The installer and 8008FB80 both shift this signed input right by one,
zero the first eight entries and populate the other eight by scaling
successive powers of the shifted input divided by 16384. The two
copies of 16384.0 live at 800B3F50 and 800B3F30. The shared calculation
uses a macro so each isolated unit still contains one entry at -O0.
800926DC calls the standalone copy on a live table update.

The stock probe above additionally forces each nonzero mode, using
preset 1 as caller data for mode 6. It checks the actual graph,
dimensions, option combinations and generated packets on a sixteen
sample main-bus pull. Explicitly setting the last coefficient to
16384 through the installed callback produces powers from 8192 down
to 64 and one command with initialization and gain 8192. These tests
exercise synthetic configurations. Stock startup uses mode zero
and no in-game caller of the separate setter has been identified.

For the setter, subtract two from the selector. Signed division by
eight selects a section and the remainder indexes the eight-slot
dispatch at 800B40B0. Both offsets round down to a multiple of eight.
Changing the last three settings never allocates missing options.
The probe tests all slots on a section with no options. The empty
constraints preserve the selector through the intermediate quotient,
its copy to the index and the subtraction that supplies the remainder.

The pull at 80092140 saves the initial mix, then visits the sections
in order. Section +8 mixes the start tap into the end tap, +A mixes back
and +C feeds the result to output 0x800. The save at 800923A8 needs
the arguments prepared while forming the second packet. Preserve the
extra save for a forward mix with no options, the **addition** when
computing the previous end for tap reuse and the strict greater-than
cursor wrap. The caller supplies an initialized graph and valid ring
dimensions. The diagnostic on a missing input does not recover.

## Normalization leaf

Before promotion the census listed 800918F0–800919D0 as an
`after_return` candidate with no edges out of its interval. The
matched mixer ends immediately before it. Its own return and delay
slot at 800919C8 and 800919CC are followed by a self-contained
36-byte leaf with its own return before the directly called ramp
builder at 800919F4. The probe checks the combined interval against
aligned pointers in the ROM, transfers in every CPU region and
LUI with ADDIU or ORI from the same register within 32 instructions.
No external reference was found. This check cannot exclude computed
targets.

The positive identification comes from the ramp builder itself.
Its block from 80091AC8 to 80091BA0 uses the same sign tests,
normalization loops and constants (1, 0.5, 0.5 at 800B4030 instead
of 800B3FC8). It writes an exponent at sp+40 in place of the leaf's
a2 output. The stock probe compares both with `math.frexp` over
the clamped positive level-ratio extremes, powers of two, zero and
negative examples. This supports the operation and the O32 argument
locations. The result is for finite inputs. No caller of the
standalone function is claimed. The next 36 bytes stay in assembly.

## Projection helpers

The [draw setup](../07/omega7-draw-start.md) establishes three direct calls
and their signatures. 8001BB04 builds a floating-point frustum through
80089D20, which calls 8008A0E0 to initialize a 4×4 identity matrix.
The draw code changes the sign of the third row and calls 80089FA0 at
8001BB64. It separately requests a packed identity from 8008A130 at
8001BB9C. The latter expands both identity and packing loops. The
frustum requires unequal left/right, bottom/top and near/far bounds.
The draw path supplies ±160, ±120, the focal length and 32767 with
scale one. The caller at 800130AC sets the focal length from
`view_divisor`, for example 256 at stage setup. Packing expects
values representable as signed 16.16. Adjacent entries share one
word of integer halves and one word of fractional halves eight words
later. Keep the unsigned operations when joining halves.

The two further entries below were `after_return` candidates. Both
have whole, closed, unshared bodies between independently anchored
neighbors. The probe scans transfers, adjacent or separated address
loads through 32 instructions and all aligned words in the image.

* 80089E50–80089F9C has its own 0x90 frame and calls the same identity
  and packing functions. It expands the same frustum construction as
  the previous entry, with a local matrix at sp+10. Four padding
  bytes follow its return slot before the packer.
* 8008A038–8008A0E0 starts its own eight-byte frame after the packer's
  return slot, finishing exactly at the identity builder. The inverse
  pair loop uses signed conversion and division by 65536. No direct
  incoming edge or materialized entry address was found for either
  candidate. The two raw word hits in the inverse interval are in
  binary resources file_39 and file_3f, at ROM offsets 373FCC and
  39526C. The first value is unaligned. The second points into the
  middle of a loop at 8008A064 that depends on earlier registers.
  Neither establishes an entry. No actual game caller is claimed.

Run `python3 tools/run_trace.py library_math baserom.z64` to check the
evidence, SDK catalog separation, both identity paths, symmetric
and asymmetric frusta, signed fractions, packed composition and
inverse conversion in stock code. These independent library
candidates use the isolated GCC swap profile and count only as
local C. No source or symbol identity with an SDK is assumed.

## Angle reduction

The Q12 wrappers at 800712E4 and 8007133C call 8008A220. Those at
800713E8 and 80071440 call 80089BD0. All four convert their integer
angle to a float with the same 0.00153398 step. The two callees
inspect bits 30 through 22 using an argument spill and a word load.
A union supplies the target float representation without an aliased
integer pointer. The empty input constraint keeps the argument slot
materialized while the original value stays live in f12.

Sine passes through tiny inputs and directly evaluates the polynomial
below 1.5 in magnitude. Both paths use the same ninth-degree odd
polynomial on a reduced angle, with separate copies of each coefficient.
Keep both subtractions for the high and low parts of pi. Cosine
uses the absolute value and shifts the reduction by pi/2. At magnitude
2^28 or greater both return the zero constant. For unordered inputs
they load the word at 800B4110. The matrix probe also checks finite
samples, cutoff, NaN result bits and both pairs of Q12 wrappers.

## Empty diagnostic and device access

The [held return](../../tasks/task8a.md) at 8008FB70 follows the last alignment
word after the SDK catalog interval ending at 8008FB68. Its own
return and delay slot end at 8008FB78. The eight padding bytes
before 8008FB80 are excluded. All fifteen references identified
by `workpkg.tail_references` are direct calls. Every one sets up a
two-character string in a0, a second string ending in .c in a1 and a
positive immediate in a2. The immediate varies within a file just as
a diagnostic line number would. Six calls are in the reconstructed
audio units. The nine others are in the device helpers below.
All eleven callers now compile exactly with the same three-argument
void declaration and discard v0. This resolves the previous signature
hold without attributing a vendor name or library version to eight
undistinguished bytes.

All six device helpers have direct callers, independent complete
returns and zero shared bytes. The [probe](../../../../tools/traces/platform/trace_resident_io.py)
checks all seven extents against every `config/sdk*.tsv` catalog.
They are independent local library candidates. Existing external
SDK helpers remain separate. The only evidence used for the new
bodies is the stock code and data, including the following sites.

* 8008A758 and 8008A788 pass direction one, an SP address, a buffer
  and a byte count to 80092F20. The caller retries on minus one.
  On success the SP address store precedes address conversion. The
  trigger writes size minus one to +C for zero or +8 otherwise.
* 8008EE8C and 8008EEA8 pair 80093140 and 800931D0, retrying the
  uncached read and write of 1FC007FC with bit three set on write.
  At 8008B1B4 and 8008B1D4 the driver supplies the same buffer to
  80093240, first with one and then zero. Preserve the 64-byte
  cache calls before direction one and after direction zero.
* 8008EF80 passes offset four and sp+14 to 80095100. 8008DDB0
  passes a device pointer, offset 05000508 and sp+24 to 80095290.
  The volatile PI status loop has no timeout. Combine the offset,
  the base and A0000000 by OR. Only the device base field is known.

Run `python3 tools/run_trace.py resident_io baserom.z64`. This runs
stock helpers with private RAM in place of the registers, checking
busy exits, access order, cache arguments, read-back and PI polling.
The cache routines are stubbed. At the SP address store in a JAL
delay slot a Unicorn memory hook replayed the callee prologue.
The probe instead observes that one word at entry to the conversion
routine. No real device or DMA is exercised. Failed alignment or
null checks call the empty diagnostic and continue. The callers
must supply valid aligned storage.

## Related access and notification helpers

The same probe checks five further non-overlapping library candidates.

* 80095330 is the write counterpart of 80095290, with the same
  volatile wait and +C base field. Calls at 8008DD28, 8008DD80,
  8008DD98 and 8008DDE0 supply the device, offset and data word.
* The SI access queue at 802ECE00 has one slot, at 800BF270.
  Initialization at 80093300 is called from 8008B5B4. Acquire at
  80093354 first checks the ready word at 800A9330. Keep a0 separate
  across the two calls in its lazy initialization path. Release at
  800933C0 posts the zero token without waiting. See the surrounding
  calls at 8008B18C and 8008B1E4, bracketing the two transfers above.
  The probe executes the queue constructor and stubs send and receive
  to check their actual arguments. It does not exercise scheduling.
* The 80093130 getter returns the pointer at 800A9320. The VI
  manager calls it at 8008AA48 and 8008AAD4 to read the retrace
  interval at +2 and, when set, the notification queue and message
  at +10 and +14. The probe checks the initial context pointer.
