# Portable placements, AZP1

`catalog.h` is an address-free C11 interface. Its caller supplies the ordered
check requirements and logical item copies. Locations and copies have
distinct zero-based indices. A 16-bit reward ID can repeat for equivalent
copies. Every token has a distinct bit in a 32-bit word. An empty mask
requires nothing. A nonzero mask requires **all** its bits. Each catalog
must supply every required token. The current profile accepts 85 checks
(V2) or 92 (V3, seven optional exits). It requires nine power items when
enabled and zero otherwise. There is no implicit conversion of a physical
record or mapping to an inventory slot.

## Generator and table

The normalized seed is 16 uppercase hexadecimal ASCII bytes. Begin each
attempt with the identity permutation. For descending indices N−1 through 1,
take SHA-256 of the ASCII domain `MKMSZR:PICKUPS:GLOBAL:V2` (or `V3`),
one zero byte, seed, one zero byte, zero-based attempt and zero-based swap
counter (both u32). Use the first eight bytes as an unsigned big-endian
number modulo index+1 and swap. This retains the generator's modulo rule.
Collect the set accessible at the **start** of each pass. Stop when no new
locations can be reached. Accept when the required tokens and power count
are met, and optionally every check is reachable. Return the first accepted
attempt below the caller's exclusive ceiling or fail without replacing its
output.

The AZP1 identifier is SHA-256 of the following complete byte string.
All integers are unsigned and big-endian. No padding. Versions or reserved
bits with other values require a new specification.

| Offset | Contents |
|---|---|
| 0 | ASCII AZP1 |
| 4 | Domain u8 (2 or 3), flags u8 (bit 0 all checks, bit 1 powers as pickups), minimum powers u8 (0–9), zero u8 |
| 8 | Required token mask u32, selected attempt u32 |
| 16 | Seed, 16 bytes |
| 32 | N u16 |
| 34 + 15i | Location i u16, requirement mask u32, item copy index u16, reward ID u16, granted mask u32, power flag u8 |

The encoder rechecks the permutation, its seed and its reachability. Only
placement-relevant, **resolved** settings are included. The table does not
encode frontend settings, inventory policy or external asset identity.
An importer must preserve stable reward IDs and token numbering with its
own versioned mapping. Never interpret these IDs as target addresses.

A caller owns a zero-initialized `Run` per verified table. Call `collect`
with that table and a non-reentrant grant callback returning success only
after the requested grant actually commits. The bit, power count and
tokens change only on success. A full inventory can refuse and retry.
The application owns XP updates, resetting the run, binding the table
identifier and storage atomics. No native save codec is promised yet.

## Verification

CTest runs [four fixed independent Python/C vectors](../tests/placements.py)
with synthetic requirements and rewards. With a trusted MKMSZ-Randomizer
checkout at `6c86468`, also run the following from the repository root.

```sh
python3 absolute-zero/tests/placements.py build/absolute-zero/linux-gcc/placement_test --randomizer ../MKMSZ-Randomizer
```

The optional import uses only the local reference's logical model. It
compares every attempt through acceptance and passes only abstract masks,
power flags and temporary reward ordinals into the C harness. The ordinal
assignment here is for comparison within each test. No mapping table,
ROM, extracted data or patcher goes into the shell or its CI.
